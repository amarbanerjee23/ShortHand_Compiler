#pragma once
#include "../../runtime/RuntimePhaseProfile.h"
// Private implementation, included only by OnnxRuntimeBackend.cpp.
#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <thread>
namespace shorthand::ai {
#if SHORTHAND_HAS_ONNXRUNTIME
namespace {
class OnnxPreparedSession final : public PreparedInference {
public:
    OnnxPreparedSession(const ModelSpec &m,const InferenceConfiguration &c)
        : maximum_(c.maximum_tensor_elements),
          memory_(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator,OrtMemTypeDefault)) {
        if (m.format!=ModelFormat::Onnx) throw std::runtime_error("prepared_execution_requires_onnx_model");
        if (!m.precision.empty() && !isSupportedCpuElementType(parseElementType(m.precision)))
            throw std::runtime_error("prepared_execution_unsupported_precision");
        if (!c.threads || c.threads>std::max(1U,std::thread::hardware_concurrency()) || c.threads>256 ||
            !maximum_ || maximum_>16U*1024U*1024U) throw std::runtime_error("invalid_prepared_configuration");
        if (m.path.empty()) throw std::runtime_error("missing_model_path");
        Ort::SessionOptions o; o.SetIntraOpNumThreads(static_cast<int>(c.threads)); o.SetInterOpNumThreads(1);
        o.SetExecutionMode(ExecutionMode::ORT_SEQUENTIAL); o.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_BASIC);
        o.AddConfigEntry("session.intra_op.allow_spinning","0"); o.AddConfigEntry("session.inter_op.allow_spinning","0");
        if (c.model_bytes.empty()) {
            const auto path = std::filesystem::u8path(m.path);
            session_=std::make_unique<Ort::Session>(ortEnv(),path.c_str(),o);
        } else session_=std::make_unique<Ort::Session>(ortEnv(),c.model_bytes.data(),c.model_bytes.size(),o);
        const auto in_count=session_->GetInputCount(), out_count=session_->GetOutputCount();
        if (in_count==0 || out_count==0) throw std::runtime_error("onnx_model_missing_input_or_output");
        const auto declared_ins=m.effectiveInputs();
        const auto declared_outs=m.effectiveOutputs();
        if (!declared_ins.empty() && declared_ins.size()!=in_count)
            throw std::runtime_error("declared_model_input_count_mismatch");
        if (!declared_outs.empty() && declared_outs.size()!=out_count)
            throw std::runtime_error("declared_model_output_count_mismatch");
        Ort::AllocatorWithDefaultOptions allocator;
        in_names_.resize(in_count); ins_.resize(in_count);
        for (std::size_t i=0;i<in_count;++i) {
            in_names_[i]=sessionInputName(*session_,i,allocator);
            auto it=session_->GetInputTypeInfo(i);
            const TensorSpec empty_spec{};
            const TensorSpec &decl=i<declared_ins.size()?declared_ins[i]:empty_spec;
            ins_[i]=spec(it.GetTensorTypeAndShapeInfo(),in_names_[i],decl);
        }
        out_names_.resize(out_count); outs_.resize(out_count);
        for (std::size_t j=0;j<out_count;++j) {
            out_names_[j]=sessionOutputName(*session_,j,allocator);
            auto ot=session_->GetOutputTypeInfo(j);
            const TensorSpec empty_spec{};
            const TensorSpec &decl=j<declared_outs.size()?declared_outs[j]:empty_spec;
            outs_[j]=spec(ot.GetTensorTypeAndShapeInfo(),out_names_[j],decl);
        }
        in_=ins_.front(); out_=outs_.front(); in_name_=in_names_.front(); out_name_=out_names_.front();
    }
    TensorSpec inputSpec() const override { return in_; }
    TensorSpec outputSpec() const override { return out_; }
    std::vector<TensorSpec> inputSpecs() const override { return ins_; }
    std::vector<TensorSpec> outputSpecs() const override { return outs_; }
    std::string runtimeVersion() const override { return OrtGetApiBase()->GetVersionString(); }
    InferenceResult run(const TensorBuffer &input) override {
        if (ins_.size()==1 && outs_.size()==1 && in_.element_type==ElementType::Float32 && out_.element_type==ElementType::Float32) {
            return runImpl<false,false>(input,nullptr);
        }
        return runMulti({input});
    }
    InferenceResult runMulti(const std::vector<TensorBuffer> &inputs) override {
        InferenceResult r; r.backend=BackendKind::OnnxRuntimeCPU; r.backend_name=r.provider_name="onnxruntime_cpu";
        r.selected_device_class="cpu"; r.selected_device_id="cpu:0";
        TelemetryTimer timer("onnxruntime_cpu","prepared_inference");
        std::size_t total_in=0;
        for (const auto &in : inputs) total_in+=in.elementCount();
        try {
            std::vector<std::size_t> order;
            if (!resolveInputBindingOrder(in_names_,inputs,order))
                throw std::runtime_error("prepared_input_count_mismatch");
            std::vector<const char *> in_ptrs(ins_.size());
            std::vector<Ort::Value> in_tensors;
            in_tensors.reserve(ins_.size());
            std::vector<std::unique_ptr<bool[]>> bool_scratch;
            for (std::size_t i=0;i<ins_.size();++i) {
                in_ptrs[i]=in_names_[i].c_str();
                const TensorBuffer &bound=inputs[order[i]];
                if (bound.spec.shape!=ins_[i].shape || effectiveBufferElementType(bound)!=ins_[i].element_type)
                    throw std::runtime_error("prepared_input_shape_or_dtype_mismatch");
                in_tensors.push_back(createTypedOrtTensor(memory_,bound,ins_[i].shape,ins_[i].element_type,true,bool_scratch));
            }
            std::vector<const char *> out_ptrs(outs_.size());
            for (std::size_t j=0;j<outs_.size();++j) out_ptrs[j]=out_names_[j].c_str();
            std::vector<Ort::Value> values=[&]() -> std::vector<Ort::Value> {
                SHORTHAND_PHASE_SCOPE(ort_run);
                return session_->Run(Ort::RunOptions{nullptr},in_ptrs.data(),in_tensors.data(),in_tensors.size(),out_ptrs.data(),out_ptrs.size());
            }();
            if (values.size()!=outs_.size()) throw std::runtime_error("prepared_output_count_mismatch");
            r.outputs.clear(); r.outputs.reserve(outs_.size());
            std::size_t total_out=0;
            for (std::size_t j=0;j<outs_.size();++j) {
                TensorBuffer out_buf=extractTypedOrtTensor(values[j],out_names_[j],true);
                if (out_buf.spec.element_type!=outs_[j].element_type ||
                    out_buf.spec.shape!=outs_[j].shape ||
                    out_buf.spec.element_count!=outs_[j].element_count)
                    throw std::runtime_error("prepared_output_shape_or_dtype_mismatch");
                total_out+=out_buf.spec.element_count;
                r.outputs.push_back(std::move(out_buf));
            }
            if (!r.outputs.empty() && r.outputs.front().spec.element_type==ElementType::Float32) {
                r.output_f32=r.outputs.front().f32_data;
            }
            r.status=InferenceStatus::Success; r.reason="executed";
            attachTelemetry(r,timer.finish("success",r.reason,total_in,total_out));
        } catch (const std::exception &e) {
            r.status=InferenceStatus::RuntimeError; r.reason=e.what(); r.output_f32.clear(); r.outputs.clear();
            attachTelemetry(r,timer.finish("runtime_error",r.reason,total_in,0));
        }
        return r;
    }
    InferenceResult runProfiled(const TensorBuffer &input,PreparedInferenceProfile &profile) override {
        profile={};
        return runImpl<true,false>(input,&profile);
    }
    InferenceResult runInto(const TensorBuffer &input,float *output,std::size_t output_elements) override {
        return runIntoImpl<false,false>(input,output,output_elements,nullptr);
    }
    InferenceResult runIntoProfiled(const TensorBuffer &input,float *output,std::size_t output_elements,
                                    PreparedInferenceProfile &profile) override {
        profile={};
        return runIntoImpl<true,false>(input,output,output_elements,&profile);
    }
    InferenceResult runApplicationValidated(const TensorBuffer &input,const ApplicationValidatedInput &) override {
        return runImpl<false,true>(input,nullptr);
    }
    InferenceResult runApplicationValidatedProfiled(const TensorBuffer &input,const ApplicationValidatedInput &,
                                                    PreparedInferenceProfile &profile) override {
        profile={};
        return runImpl<true,true>(input,&profile);
    }
    InferenceResult runApplicationValidatedInto(const TensorBuffer &input,const ApplicationValidatedInput &,
                                                float *output,std::size_t output_elements) override {
        return runIntoImpl<false,true>(input,output,output_elements,nullptr);
    }
    InferenceResult runApplicationValidatedIntoProfiled(const TensorBuffer &input,const ApplicationValidatedInput &,
                                                         float *output,std::size_t output_elements,
                                                         PreparedInferenceProfile &profile) override {
        profile={};
        return runIntoImpl<true,true>(input,output,output_elements,&profile);
    }
private:
    template<bool Profiled,bool ApplicationValidated>
    InferenceResult runIntoImpl(const TensorBuffer &input,float *output,std::size_t output_elements,
                                PreparedInferenceProfile *profile) {
        using Clock=std::chrono::steady_clock;
        Clock::time_point begin{},validation{},tensor_setup{},invoke{},copy{},telemetry{};
        if constexpr (Profiled) begin=Clock::now();
        InferenceResult r; r.backend=BackendKind::OnnxRuntimeCPU; r.backend_name=r.provider_name="onnxruntime_cpu";
        r.selected_device_class="cpu"; r.selected_device_id="cpu:0"; TelemetryTimer timer("onnxruntime_cpu","prepared_inference");
        try {
            if constexpr (Profiled) validation=Clock::now();
            if (ins_.size()!=1 || outs_.size()!=1 || in_.element_type!=ElementType::Float32 || out_.element_type!=ElementType::Float32)
                throw std::runtime_error("prepared_run_into_requires_single_io_float32");
            if (!output || output_elements!=out_.element_count)
                throw std::runtime_error("invalid_preallocated_output");
            if (input.f32Data()==nullptr || input.spec.element_type!=ElementType::Float32 || input.spec.shape!=in_.shape ||
                input.f32Size()!=in_.element_count)
                throw std::runtime_error("prepared_input_shape_or_dtype_mismatch");
            if constexpr (!ApplicationValidated)
                for (std::size_t i=0;i<input.f32Size();++i) if (!std::isfinite(input.f32Data()[i])) throw std::runtime_error("nonfinite_prepared_input");
            if constexpr (Profiled) tensor_setup=Clock::now();
            auto input_tensor=Ort::Value::CreateTensor<float>(
                memory_,const_cast<float *>(input.f32Data()),input.f32Size(),
                in_.shape.data(),in_.shape.size());
            auto output_tensor=Ort::Value::CreateTensor<float>(
                memory_,output,output_elements,out_.shape.data(),out_.shape.size());
            const char *inputs[]={in_name_.c_str()}, *outputs[]={out_name_.c_str()};
            if constexpr (Profiled) invoke=Clock::now();
            {
                SHORTHAND_PHASE_SCOPE(ort_run);
                session_->Run(Ort::RunOptions{nullptr},inputs,&input_tensor,1,outputs,&output_tensor,1);
            }
            if constexpr (Profiled) copy=Clock::now();
            if (!output_tensor.IsTensor()) throw std::runtime_error("prepared_output_not_tensor");
            auto info=output_tensor.GetTensorTypeAndShapeInfo();
            if (info.GetElementType()!=ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT ||
                !matchesOutputShape(info) || info.GetElementCount()!=out_.element_count)
                throw std::runtime_error("prepared_output_shape_or_dtype_mismatch");
            r.status=InferenceStatus::Success; r.reason="executed"; r.output_elements=output_elements;
            if constexpr (Profiled) telemetry=Clock::now();
            const auto record=timer.finish("success",r.reason,input.f32Size(),output_elements);
            if constexpr (ApplicationValidated) attachTelemetryScalars(r,record);
            else attachTelemetry(r,record);
            if constexpr (Profiled) {
                const auto end=Clock::now();
                auto ns=[](Clock::time_point a,Clock::time_point b) {
                    return static_cast<std::uint64_t>(
                        std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count());
                };
                profile->setup_ns=ns(begin,validation);
                profile->input_validation_ns=ns(validation,tensor_setup);
                profile->tensor_setup_ns=ns(tensor_setup,invoke);
                profile->session_run_ns=ns(invoke,copy);
                // Retain the historical field name. On this path the stage is
                // output binding/metadata validation; there is no output copy.
                profile->output_copy_ns=ns(copy,telemetry);
                profile->telemetry_ns=ns(telemetry,end);
                profile->total_ns=ns(begin,end);
                profile->success=true;
            }
        } catch (const std::exception &e) {
            r.status=InferenceStatus::RuntimeError; r.reason=e.what(); r.output_f32.clear();
            const auto record=timer.finish("runtime_error",r.reason,input.f32Size(),0);
            if constexpr (ApplicationValidated) attachTelemetryScalars(r,record);
            else attachTelemetry(r,record);
        }
        return r;
    }

    template<bool Profiled,bool ApplicationValidated>
    InferenceResult runImpl(const TensorBuffer &input,PreparedInferenceProfile *profile) {
        using Clock=std::chrono::steady_clock;
        Clock::time_point begin{},validation{},tensor_setup{},invoke{},copy{},telemetry{};
        if constexpr (Profiled) begin=Clock::now();
        InferenceResult r; r.backend=BackendKind::OnnxRuntimeCPU; r.backend_name=r.provider_name="onnxruntime_cpu";
        r.selected_device_class="cpu"; r.selected_device_id="cpu:0"; TelemetryTimer timer("onnxruntime_cpu","prepared_inference");
        try {
            if constexpr (Profiled) validation=Clock::now();
            if (input.f32Data()==nullptr || input.spec.element_type!=ElementType::Float32 || input.spec.shape!=in_.shape || input.f32Size()!=in_.element_count)
                throw std::runtime_error("prepared_input_shape_or_dtype_mismatch");
            if constexpr (!ApplicationValidated)
                for (std::size_t i=0;i<input.f32Size();++i) if (!std::isfinite(input.f32Data()[i])) throw std::runtime_error("nonfinite_prepared_input");
            if constexpr (Profiled) tensor_setup=Clock::now();
            auto tensor=Ort::Value::CreateTensor<float>(memory_,const_cast<float *>(input.f32Data()),input.f32Size(),in_.shape.data(),in_.shape.size());
            const char *inputs[]={in_name_.c_str()}, *outputs[]={out_name_.c_str()};
            if constexpr (Profiled) invoke=Clock::now();
            std::vector<Ort::Value> values=[&]() -> std::vector<Ort::Value> {
                SHORTHAND_PHASE_SCOPE(ort_run);
                return session_->Run(Ort::RunOptions{nullptr},inputs,&tensor,1,outputs,1);
            }();
            if constexpr (Profiled) copy=Clock::now();
            if (values.size()!=1 || !values.front().IsTensor()) throw std::runtime_error("prepared_output_not_tensor");
            auto info=values.front().GetTensorTypeAndShapeInfo();
            if (info.GetElementType()!=ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT || !matchesOutputShape(info) || info.GetElementCount()!=out_.element_count)
                throw std::runtime_error("prepared_output_shape_or_dtype_mismatch");
            const auto *data=values.front().GetTensorData<float>(); r.output_f32.assign(data,data+out_.element_count);
            r.status=InferenceStatus::Success; r.reason="executed";
            if constexpr (Profiled) telemetry=Clock::now();
            const auto record=timer.finish("success",r.reason,input.f32Size(),r.output_f32.size());
            if constexpr (ApplicationValidated) attachTelemetryScalars(r,record);
            else attachTelemetry(r,record);
            if constexpr (Profiled) {
                const auto end=Clock::now();
                auto ns=[](Clock::time_point a,Clock::time_point b) {
                    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count());
                };
                profile->setup_ns=ns(begin,validation);
                profile->input_validation_ns=ns(validation,tensor_setup);
                profile->tensor_setup_ns=ns(tensor_setup,invoke);
                profile->session_run_ns=ns(invoke,copy);
                profile->output_copy_ns=ns(copy,telemetry);
                profile->telemetry_ns=ns(telemetry,end);
                profile->total_ns=ns(begin,end);
                profile->success=true;
            }
        } catch (const std::exception &e) {
            r.status=InferenceStatus::RuntimeError; r.reason=e.what(); r.output_f32.clear();
            const auto record=timer.finish("runtime_error",r.reason,input.f32Size(),0);
            if constexpr (ApplicationValidated) attachTelemetryScalars(r,record);
            else attachTelemetry(r,record);
        }
        return r;
    }
private:
    // Avoid a temporary vector for each inference on common tensor ranks.
    // Storage is local to the call, including for concurrent session users.
    bool matchesOutputShape(const Ort::TensorTypeAndShapeInfo &info) const {
        std::array<int64_t, 8> dimensions;
        const auto rank = out_.shape.size();
        if (rank > dimensions.size()) return info.GetShape() == out_.shape;
        if (info.GetDimensionsCount() != rank) return false;
        Ort::ThrowOnError(Ort::GetApi().GetDimensions(info, dimensions.data(), rank));
        return std::equal(out_.shape.begin(), out_.shape.end(), dimensions.begin());
    }

    TensorSpec spec(const Ort::ConstTensorTypeAndShapeInfo &info,const std::string &name,const TensorSpec &declared) const {
        const ElementType elem_type = elementTypeFromOrt(info.GetElementType());
        if (elem_type==ElementType::Unknown) throw std::runtime_error("prepared_tensor_precision_unsupported");
        if (declared.element_type!=ElementType::Unknown && declared.element_type!=elem_type)
            throw std::runtime_error("declared_model_dtype_mismatch");
        TensorSpec s; s.name=name; s.element_type=elem_type; s.shape=info.GetShape(); std::size_t count=1;
        if (s.shape.empty() || (!declared.shape.empty() && declared.shape.size()!=s.shape.size())) throw std::runtime_error("declared_model_rank_mismatch");
        for (std::size_t i=0;i<s.shape.size();++i) {
            if (s.shape[i]<=0) {
                if (declared.shape.size()!=s.shape.size() || declared.shape[i]<=0) throw std::runtime_error("dynamic_shape_requires_concrete_workload");
                s.shape[i]=declared.shape[i];
            }
            if (!declared.shape.empty() && declared.shape[i]!=s.shape[i]) throw std::runtime_error("declared_model_shape_mismatch");
            if (static_cast<std::uint64_t>(s.shape[i])>maximum_/count) throw std::runtime_error("prepared_tensor_size_limit");
            count*=static_cast<std::size_t>(s.shape[i]);
        }
        s.element_count=count; return s;
    }
    std::unique_ptr<Ort::Session> session_; std::size_t maximum_; Ort::MemoryInfo memory_;
    TensorSpec in_,out_; std::string in_name_,out_name_;
    std::vector<TensorSpec> ins_,outs_; std::vector<std::string> in_names_,out_names_;
};
}
#endif
std::unique_ptr<PreparedInference> OnnxRuntimeBackend::prepare(const ModelSpec &m,const InferenceConfiguration &c,std::string &error) {
#if SHORTHAND_HAS_ONNXRUNTIME
    try { auto p=std::make_unique<OnnxPreparedSession>(m,c); error.clear(); return p; }
    catch (const std::exception &e) { error=e.what(); }
#else
    (void)m; (void)c; error="onnxruntime_sdk_unavailable";
#endif
    return nullptr;
}
}
