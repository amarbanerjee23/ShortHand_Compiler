#include "ShortHand/Conversion/Lowering.h"
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <set>

namespace shorthand::lowering {
namespace {
namespace sir = semantic_ir;
using T = sir::ScalarType;
using E = sir::Expression;
using S = sir::Statement;
struct Verifier {
    const sir::ProgramIR &p;
    std::string &error;
    std::map<std::string,sir::Variable> globals;
    std::map<std::string,const sir::Function *> functions;
    std::vector<std::map<std::string,sir::Variable>> scopes;
    std::vector<std::set<std::string>> labels;
    std::map<std::string,const sir::Composite *> composites;
    T result=T::Int32;
    std::string resultComposite;
    unsigned loops=0, depth=0;
    std::size_t nodes=0;
    Verifier(const sir::ProgramIR &program,std::string &diagnostic):p(program),error(diagnostic) {}
    bool fail(const std::string &text) { if(error.empty()) error=text; return false; }
    bool identifier(const std::string &s) {
        if(s.empty() || s.rfind("__sh_",0)==0 || s.rfind("short_",0)==0) return false;
        for(std::size_t i=0;i<s.size();++i) {
            const unsigned char c=s[i];
            if(!(c=='_' || (c>='a'&&c<='z') || (c>='A'&&c<='Z') || (i>0&&c>='0'&&c<='9'))) return false;
        }
        return true;
    }
    bool scalar(T t) { return t==T::Int32||t==T::Bool||t==T::Float64||t==T::String; }
    bool numeric(T t) { return t==T::Int32||t==T::Float64; }
    bool element(sir::ElementType t) {
        return t >= sir::ElementType::Float32 && t <= sir::ElementType::Bool;
    }
    bool supportedTensorElement(sir::ElementType t) {
        return t == sir::ElementType::Float32 || t == sir::ElementType::Float64 ||
               t == sir::ElementType::Float16 || t == sir::ElementType::Int32 ||
               t == sir::ElementType::Int64 || t == sir::ElementType::Int8 ||
               t == sir::ElementType::UInt8 || t == sir::ElementType::Bool;
    }
    static std::int64_t elementBytes(sir::ElementType t) {
        switch (t) {
        case sir::ElementType::Float64:
        case sir::ElementType::Int64:
            return 8;
        case sir::ElementType::Float32:
        case sir::ElementType::Int32:
            return 4;
        case sir::ElementType::Float16:
        case sir::ElementType::BFloat16:
            return 2;
        default:
            return 1;
        }
    }
    static T tensorScalarType(sir::ElementType t) {
        if (t == sir::ElementType::Bool)
            return T::Bool;
        return (t == sir::ElementType::Int32 || t == sir::ElementType::Int64 ||
                t == sir::ElementType::Int8 || t == sir::ElementType::UInt8 ||
                t == sir::ElementType::Int4)
                   ? T::Int32
                   : T::Float64;
    }
    bool backend(sir::BackendKind k) { return k>=sir::BackendKind::Fallback&&k<=sir::BackendKind::LlamaCpp; }
    bool condition(T t) { return t==T::Bool||t==T::Int32; }
    bool valueType(T t,const std::string &id) { return t==T::Composite ? composites.count(id)!=0 : scalar(t)&&id.empty(); }
    bool same(const E &a,const E &b) { return a.type==b.type&&a.composite==b.composite; }
    std::vector<T> fields(const sir::Composite &c) {
        auto result=c.fields;
        if(c.kind==sir::Composite::Kind::Enum||c.kind==sir::Composite::Kind::Option||c.kind==sir::Composite::Kind::Result) result.insert(result.begin(),T::Int32);
        return result;
    }
    bool variable(const sir::Variable &v) {
        return (identifier(v.name)&&valueType(v.type,v.composite)&&v.extent>=0&&v.extent<=65536&&
            !(v.extent>0&&(v.type==T::String||v.type==T::Composite))) || fail("invalid variable type, name or extent: "+v.name);
    }
    const sir::Variable *lookup(const std::string &name) {
        for(auto it=scopes.rbegin();it!=scopes.rend();++it) { auto f=it->find(name); if(f!=it->end()) return &f->second; }
        auto f=globals.find(name); return f==globals.end()?nullptr:&f->second;
    }
    bool expr(const E &e, bool lvalue=false) {
        if(++nodes>100000 || depth++>=256) { --depth; return fail("SemanticIR work/depth limit exceeded"); }
        bool ok=exprImpl(e,lvalue); --depth; return ok;
    }
    bool exprImpl(const E &e,bool lvalue) {
        if(e.type!=T::Void&&!valueType(e.type,e.composite)) return fail("invalid expression type identity");
        if(lvalue && e.kind!=E::Kind::Variable && e.kind!=E::Kind::Index && e.kind!=E::Kind::TensorIndex) return fail("assignment/input requires a variable");
        for(const auto &arg:e.operands) if(!expr(arg)) return false;
        switch(e.kind) {
        case E::Kind::Integer: return (e.type==T::Int32&&e.operands.empty())||fail("invalid integer expression");
        case E::Kind::Boolean: return (e.type==T::Bool&&(e.integer==0||e.integer==1)&&e.operands.empty())||fail("invalid bool expression");
        case E::Kind::Float: return (e.type==T::Float64&&std::isfinite(e.decimal)&&e.operands.empty())||fail("invalid float expression");
        case E::Kind::String: return (e.type==T::String&&e.operands.empty()&&e.name.find('\0')==std::string::npos)||fail("invalid string expression");
        case E::Kind::Variable: case E::Kind::Index: {
            auto *v=lookup(e.name); bool index=e.kind==E::Kind::Index;
            return (v&&v->type==e.type&&v->composite==e.composite&&(v->extent>0)==index&&e.operands.size()==(index?1U:0U)&&
                    (!index||e.operands[0].type==T::Int32))||fail("unresolved or mistyped variable: "+e.name);
        }
        case E::Kind::Unary:
            if(e.operands.size()!=1) return fail("invalid unary expression");
            if(e.opcode==1) return (e.type==e.operands[0].type&&numeric(e.type))||fail("invalid unary negation");
            if(e.opcode==2) return (e.type==T::Bool&&condition(e.operands[0].type))||fail("invalid logical negation");
            if(e.opcode==3) return (e.type==T::Int32&&(numeric(e.operands[0].type)||e.operands[0].type==T::Bool))||fail("invalid int() conversion");
            if(e.opcode==4) return (e.type==T::Float64&&(numeric(e.operands[0].type)||e.operands[0].type==T::Bool))||fail("invalid float() conversion");
            return fail("invalid unary expression");
        case E::Kind::Binary: {
            if(e.operands.size()!=2) return fail("binary expression requires two operands");
            T a=e.operands[0].type,b=e.operands[1].type;
            if(a!=b) return fail("binary operands require exact types");
            bool ok=false;
            if(e.opcode>=1&&e.opcode<=4) ok=numeric(a)&&e.type==a;
            else if(e.opcode==5) ok=a==T::Int32&&e.type==a;
            else if(e.opcode>=6&&e.opcode<=9) ok=numeric(a)&&e.type==T::Bool;
            else if(e.opcode==10||e.opcode==11) ok=scalar(a)&&e.type==T::Bool;
            else if(e.opcode==12||e.opcode==13) ok=condition(a)&&e.type==T::Bool;
            return ok||fail("unsupported binary operation/type");
        }
        case E::Kind::Call: {
            if(e.name=="std.math.sqrt"||e.name=="std.math.exp"||e.name=="std.math.log"||e.name=="std.math.sin"||e.name=="std.math.cos") {
                return (e.type==T::Float64&&e.operands.size()==1&&e.operands[0].type==T::Float64)||fail("invalid std.math call: "+e.name);
            }
            if(e.name=="std.math.abs") {
                return (e.operands.size()==1&&numeric(e.operands[0].type)&&e.type==e.operands[0].type)||fail("invalid std.math.abs call");
            }
            if(e.name=="std.math.min"||e.name=="std.math.max") {
                return (e.operands.size()==2&&numeric(e.operands[0].type)&&e.operands[0].type==e.operands[1].type&&e.type==e.operands[0].type)||fail("invalid std.math call: "+e.name);
            }
            if(e.name=="std.str.length") {
                return (e.type==T::Int32&&e.operands.size()==1&&e.operands[0].type==T::String)||fail("invalid std.str.length call");
            }
            if(e.name=="std.str.from_utf8"||e.name=="std.str.create") {
                return (e.type==T::String&&e.operands.size()==1&&e.operands[0].type==T::String)||fail("invalid std.str call: "+e.name);
            }
            if(e.name=="std.str.concat") {
                return (e.type==T::String&&e.operands.size()==2&&e.operands[0].type==T::String&&e.operands[1].type==T::String)||fail("invalid std.str.concat call");
            }
            if(e.name=="std.str.slice") {
                return (e.type==T::String&&e.operands.size()==3&&e.operands[0].type==T::String&&e.operands[1].type==T::Int32&&e.operands[2].type==T::Int32)||fail("invalid std.str.slice call");
            }
            if(e.name=="std.tensor.add"||e.name=="std.tensor.sub"||e.name=="std.tensor.mul"||e.name=="std.tensor.matmul") {
                return (e.type==T::Void&&e.operands.size()==3&&
                        e.operands[0].kind==E::Kind::TensorRef&&e.operands[1].kind==E::Kind::TensorRef&&e.operands[2].kind==E::Kind::TensorRef)||fail("invalid std.tensor call: "+e.name);
            }
            if(e.name=="std.tensor.scale") {
                return (e.type==T::Void&&e.operands.size()==3&&
                        e.operands[0].kind==E::Kind::TensorRef&&numeric(e.operands[1].type)&&e.operands[2].kind==E::Kind::TensorRef)||fail("invalid std.tensor.scale call");
            }
            auto f=functions.find(e.name);
            if(f==functions.end()||f->second->result!=e.type||f->second->result_composite!=e.composite||f->second->parameters.size()!=e.operands.size()) return fail("unresolved/mistyped call: "+e.name);
            for(std::size_t i=0;i<e.operands.size();++i) if(e.operands[i].type!=f->second->parameters[i].type||e.operands[i].composite!=f->second->parameters[i].composite) return fail("call argument type mismatch");
            return true;
        }
        case E::Kind::Construct: {
            if(e.type!=T::Composite) return fail("constructor requires composite type");
            const auto &c=*composites.at(e.composite);
            if(c.kind==sir::Composite::Kind::Slice) return fail("slice requires an array owner");
            auto expected=fields(c);
            if(expected.size()!=e.operands.size()) return fail("constructor arity mismatch");
            for(std::size_t i=0;i<expected.size();++i) if(expected[i]!=e.operands[i].type) return fail("constructor field type mismatch");
            return true;
        }
        case E::Kind::Project: {
            if(e.operands.size()!=1||e.operands[0].type!=T::Composite) return fail("projection requires a composite value");
            const auto &c=*composites.at(e.operands[0].composite); auto expected=fields(c);
            if (c.kind == sir::Composite::Kind::Slice)
                return (e.integer == 1 && e.type == T::Int32) ||
                       fail("slice projection only supports length");
            return (e.integer >= 0 && static_cast<std::size_t>(e.integer) < expected.size() &&
                    e.type == expected[e.integer]) ||
                   fail("projection index/type mismatch");
        }
        case E::Kind::Slice: {
            auto v=globals.find(e.name);
            if(e.type!=T::Composite||composites.at(e.composite)->kind!=sir::Composite::Kind::Slice||v==globals.end()||v->second.extent<=0||lookup(e.name)!=&v->second||e.operands.size()!=2) return fail("slice requires an unshadowed global array with program lifetime");
            return (v->second.type==composites.at(e.composite)->fields[0]&&e.operands[0].type==T::Int32&&e.operands[1].type==T::Int32)||fail("slice element/range type mismatch");
        }
        case E::Kind::SliceIndex: {
            auto *v=lookup(e.name); if(!v||v->type!=T::Composite) return fail("slice indexing requires a slice variable");
            const auto &c=*composites.at(v->composite);
            return (c.kind==sir::Composite::Kind::Slice&&e.type==c.fields[0]&&e.operands.size()==1&&e.operands[0].type==T::Int32)||fail("slice index type mismatch");
        }
        case E::Kind::TensorIndex:
            for(const auto &t:p.tensors) if(t.name==e.name) {
                if(!supportedTensorElement(t.element_type)) return fail("unsupported tensor element type for indexing");
                if(e.type!=tensorScalarType(t.element_type)) return fail("tensor access result type mismatch");
                const int rank = t.rank > 0 ? t.rank : static_cast<int>(t.shape.dims.size());
                if(e.operands.size()!=1 && static_cast<int>(e.operands.size())!=rank) return fail("tensor index rank mismatch");
                for(const auto &idx:e.operands) if(idx.type!=T::Int32) return fail("tensor index requires int32");
                return true;
            }
            return fail("unknown tensor");
        case E::Kind::TensorRef:
            if(e.type!=T::Void||!e.operands.empty()) return fail("invalid tensor reference");
            for(const auto &t:p.tensors) if(t.name==e.name) return true;
            return fail("unknown tensor reference: "+e.name);
        }
        return fail("unknown expression kind");
    }
    bool stmt(const S &s) {
        if(++nodes>100000 || depth++>=256) { --depth; return fail("SemanticIR work/depth limit exceeded"); }
        bool ok=stmtImpl(s); --depth; return ok;
    }
    bool stmtImpl(const S &s) {
        if(p.aot_mode!=sir::AotMode::Runtime && s.kind==S::Kind::LegacyInfer) return fail("legacy string inference is outside explicit tensor AOT modes");
        for(const auto &e:s.expressions) if(!expr(e)) return false;
        auto count=[&](std::size_t n) { return s.expressions.size()==n||fail("statement operand count mismatch"); };
        switch(s.kind) {
        case S::Kind::Block: {
            if(!count(0)) return false;
            if(s.lexical_scope) scopes.push_back({});
            labels.push_back({});
            for(const auto &child:s.body) if(child.kind==S::Kind::Label && (!identifier(child.name)||!labels.back().insert(child.name).second)) return fail("invalid or duplicate label");
            for(const auto &child:s.body) if(!stmt(child)) return false;
            labels.pop_back(); if(s.lexical_scope) scopes.pop_back(); return true;
        }
        case S::Kind::Declare:
            if(!count(0)) return false;
            for(const auto &v:s.variables) if(!variable(v)||!scopes.back().emplace(v.name,v).second) return fail("duplicate/invalid local variable");
            return true;
        case S::Kind::Assign:
            return (count(2)&&expr(s.expressions[0],true)&&same(s.expressions[0],s.expressions[1]))||fail("assignment type mismatch");
        case S::Kind::Update: {
            if(!count(2)||s.expressions[0].type!=T::Composite||!expr(s.expressions[0],true)) return fail("update requires a record variable");
            const auto &c=*composites.at(s.expressions[0].composite);
            return (c.kind==sir::Composite::Kind::Record&&s.declaration<c.fields.size()&&c.fields[s.declaration]==s.expressions[1].type)||fail("record update type mismatch");
        }
        case S::Kind::Expression: return count(1);
        case S::Kind::Read:
            for (const auto &e : s.expressions)
                if (!expr(e, true) || !numeric(e.type))
                    return fail("unsupported read target");
            return !s.expressions.empty()||fail("empty read");
        case S::Kind::Print:
            for(const auto &e:s.expressions) if(!scalar(e.type)) return fail("cannot print void");
            return !s.expressions.empty()||fail("empty print");
        case S::Kind::If: case S::Kind::While:
            if(!count(1)||!condition(s.expressions[0].type)) return fail("invalid control condition");
            break;
        case S::Kind::For:
            if(!count(4)||!expr(s.expressions[0],true)) return false;
            for(const auto &e:s.expressions) if(e.type!=T::Int32) return fail("for operands require int32");
            break;
        case S::Kind::Break: case S::Kind::Continue: return (count(0)&&loops>0)||fail("loop control outside loop");
        case S::Kind::Return: return (count(result==T::Void?0:1)&&(result==T::Void||(s.expressions[0].type==result&&s.expressions[0].composite==resultComposite)))||fail("return type mismatch");
        case S::Kind::Goto:
            return (s.expressions.size()<=1&&(!s.expressions.size()||condition(s.expressions[0].type))&&!labels.empty()&&labels.back().count(s.name))||fail("unresolved goto");
        case S::Kind::Label: return (count(0)&&!labels.empty()&&labels.back().count(s.name))||fail("unresolved label");
        case S::Kind::Model: return (count(0)&&s.declaration<p.models.size())||fail("invalid model declaration index");
        case S::Kind::Tensor: {
            if(s.declaration>=p.tensors.size()) return fail("invalid tensor declaration index");
            const auto &t=p.tensors[s.declaration];
            if(t.dynamic) {
                if(s.expressions.size()!=static_cast<std::size_t>(t.rank)) return fail("dynamic tensor dimension expression count mismatch");
                for(const auto &e:s.expressions) if(e.type!=T::Int32) return fail("dynamic tensor dimension requires int32");
                return true;
            }
            return count(0);
        }
        case S::Kind::Infer: return (count(0)&&s.declaration<p.inferences.size())||fail("invalid inference index");
        case S::Kind::LoadTensor: {
            if (s.expressions.empty() || s.expressions.size() > 2)
                return fail("load_tensor requires path and optional format");
            for (const auto &e : s.expressions)
                if (e.type != T::String)
                    return fail("load_tensor arguments must be string");
            for (const auto &t : p.tensors)
                if (t.name == s.name)
                    return t.element_type == sir::ElementType::Float32 ||
                           fail("load_tensor requires f32 tensor");
            return fail("load_tensor references unknown tensor");
        }
        case S::Kind::Contract: return (count(0)&&s.declaration<p.contracts.size())||fail("invalid contract index");
        case S::Kind::Measurement: return (count(0)&&s.declaration<p.measurements.size())||fail("invalid measurement index");
        case S::Kind::LegacyInfer: return (count(0)&&s.strings.size()==3)||fail("invalid legacy inference");
        case S::Kind::GreenReport:
            if(!count(3)) return false;
            for(const auto &e:s.expressions) if(e.type!=T::Int32) return fail("legacy GreenAI quantities require int32");
            return true;
        case S::Kind::Evidence: return count(0);
        default: return fail("unknown statement kind");
        }
        bool loop=s.kind==S::Kind::For||s.kind==S::Kind::While;
        if(loop) ++loops;
        for(const auto &child:s.body) if(!stmt(child)) return false;
        if(loop) --loops;
        for(const auto &child:s.alternative) if(!stmt(child)) return false;
        return true;
    }
    bool run() {
        for(const auto &c:p.composites) {
            if(!identifier(c.name)||!composites.emplace(c.name,&c).second) return fail("invalid/duplicate composite identity");
            using K=sir::Composite::Kind;
            if(c.fields.size()>256||c.names.size()>256) return fail("composite size limit exceeded");
            if(c.kind==K::Record) { if(c.fields.empty()) return fail("empty record"); }
            else if(c.kind==K::Enum) { if(!c.fields.empty()||c.names.empty()) return fail("invalid enum"); }
            else if(c.kind==K::Option||c.kind==K::Slice) { if(c.fields.size()!=1) return fail("invalid payload arity"); }
            else if(c.kind==K::Result) { if(c.fields.size()!=2) return fail("invalid result arity"); }
            else return fail("unknown composite kind");
            if(c.kind!=K::Enum&&c.fields.size()!=c.names.size()) return fail("field names/types differ");
            for(T field:c.fields) if(!scalar(field)||(c.kind==K::Slice&&!numeric(field))) return fail("unsupported composite payload type");
            std::set<std::string> names;
            for(const auto &name:c.names) if(!identifier(name)||!names.insert(name).second) return fail("invalid/duplicate composite field or variant");
        }
        const std::set<std::string> reserved={"main","printf","scanf","strcmp","write","exit","malloc","free"};
        for(const auto &v:p.globals) if(!variable(v)||reserved.count(v.name)||!globals.emplace(v.name,v).second) return fail("invalid/duplicate/reserved global");
        for(const auto &f:p.functions) {
            if(!identifier(f.name)||reserved.count(f.name)||globals.count(f.name)||!functions.emplace(f.name,&f).second||(!valueType(f.result,f.result_composite)&&!(f.result==T::Void&&f.result_composite.empty()))) return fail("invalid/duplicate/reserved function");
        }
        if(p.aot_mode!=sir::AotMode::Runtime && p.aot_mode!=sir::AotMode::Only && p.aot_mode!=sir::AotMode::Hybrid) return fail("invalid AOT mode");
        if(p.aot_mode==sir::AotMode::Only && (!p.contracts.empty() || !p.measurements.empty())) return fail("standalone AOT has runtime measurement dependencies");
        if(p.aot_mode!=sir::AotMode::Runtime) {
            if(p.models.size()>16) return fail("AOT model limit exceeded");
            for(const auto &v:p.globals) if(v.name.rfind("sh_aot_v1_",0)==0) return fail("reserved AOT support symbol");
            for(const auto &f:p.functions) if(f.name.rfind("sh_aot_v1_",0)==0) return fail("reserved AOT support symbol");
        }
        std::map<std::string,const sir::AffineKernel *> identities;
        std::size_t constants=0;
        std::set<std::string> modelNames,tensorNames,contractNames;
        auto tensorShape = [&](const sir::TensorShape &s, sir::ElementType elem) {
            if (!s.isStatic())
                return false;
            const std::int64_t n = s.elementCount();
            const std::int64_t maxBytes = 1LL << 30;
            const std::int64_t b = elementBytes(elem);
            return n > 0 && n <= maxBytes / b;
        };
        for (const auto &m : p.models) {
            if (!identifier(m.name) || !modelNames.insert(m.name).second || !element(m.precision) ||
                !tensorShape(m.input_shape, m.precision) ||
                !tensorShape(m.output_shape, m.precision) || m.format < sir::ModelFormat::Onnx ||
                m.format > sir::ModelFormat::GGUF || m.backend_preference.empty())
                return fail("invalid model signature or duplicate model");
            for(auto k:m.backend_preference) if(!backend(k)) return fail("unknown model backend");
            if(p.aot_mode==sir::AotMode::Only && !m.aot) return fail("AOT-only model has no supported kernel");
            if(m.aot) {
                const auto &a=*m.aot;
                if (p.aot_mode == sir::AotMode::Runtime || m.format != sir::ModelFormat::Onnx ||
                    m.precision != sir::ElementType::Float32 ||
                    m.backend_preference !=
                        std::vector<sir::BackendKind>{sir::BackendKind::OnnxRuntimeCPU} ||
                    a.sha256.size() != 64 ||
                    a.sha256.find_first_not_of("0123456789abcdef") != std::string::npos)
                    return fail("invalid bounded AOT descriptor");
                if (a.layers.empty()) {
                    if (!a.batch || !a.inputs || !a.outputs || a.batch > 1024 || a.inputs > 1024 ||
                        a.outputs > 1024 || a.batch * a.inputs > 65536 ||
                        a.batch * a.outputs > 65536 || a.weights.size() != a.inputs * a.outputs ||
                        a.bias.size() != a.outputs ||
                        m.input_shape.dims !=
                            std::vector<int64_t>{static_cast<int64_t>(a.batch),
                                                 static_cast<int64_t>(a.inputs)} ||
                        m.output_shape.dims !=
                            std::vector<int64_t>{static_cast<int64_t>(a.batch),
                                                 static_cast<int64_t>(a.outputs)})
                        return fail("invalid bounded AOT descriptor");
                    constants += a.weights.size() + a.bias.size();
                    if (constants > 16 * 1024 * 1024)
                        return fail("AOT constant limit exceeded");
                    for (float v : a.weights)
                        if (!std::isfinite(v))
                            return fail("non-finite AOT weight");
                    for (float v : a.bias)
                        if (!std::isfinite(v))
                            return fail("non-finite AOT bias");
                } else {
                    if (a.layers.size() > 64)
                        return fail("AOT layer limit exceeded");
                    const auto &first = a.layers.front(), &last = a.layers.back();
                    const std::vector<int64_t> expected_in = {
                        static_cast<int64_t>(first.trans_a ? first.inputs : first.m),
                        static_cast<int64_t>(first.trans_a ? first.m : first.inputs)};
                    const std::vector<int64_t> expected_out = {static_cast<int64_t>(last.m),
                                                               static_cast<int64_t>(last.outputs)};
                    if (m.input_shape.dims != expected_in || m.output_shape.dims != expected_out)
                        return fail("invalid bounded AOT descriptor");
                    std::size_t max_inter = 0;
                    for (std::size_t li = 0; li < a.layers.size(); ++li) {
                        const auto &l = a.layers[li];
                        if (!l.m || !l.inputs || !l.outputs || l.m > 1024 || l.inputs > 1024 ||
                            l.outputs > 1024 || l.m * l.inputs > 65536 || l.m * l.outputs > 65536 ||
                            l.weights.size() != l.inputs * l.outputs ||
                            (!l.bias.empty() && l.bias.size() != l.outputs) ||
                            !std::isfinite(l.alpha) || !std::isfinite(l.beta))
                            return fail("invalid bounded AOT layer descriptor");
                        if (li + 1 < a.layers.size()) {
                            const auto &nx = a.layers[li + 1];
                            const std::size_t nx_in_rows = nx.trans_a ? nx.inputs : nx.m;
                            const std::size_t nx_in_cols = nx.trans_a ? nx.m : nx.inputs;
                            if (l.m != nx_in_rows || l.outputs != nx_in_cols)
                                return fail("AOT layer shape mismatch");
                            max_inter = std::max(max_inter, l.m * l.outputs);
                        }
                        constants += l.weights.size() + l.bias.size();
                        if (constants > 16 * 1024 * 1024)
                            return fail("AOT constant limit exceeded");
                        for (float v : l.weights)
                            if (!std::isfinite(v))
                                return fail("non-finite AOT weight");
                        for (float v : l.bias)
                            if (!std::isfinite(v))
                                return fail("non-finite AOT bias");
                    }
                    const std::size_t out_elems = last.m * last.outputs;
                    const std::size_t min_ws =
                        a.layers.size() == 1
                            ? out_elems
                            : (out_elems + (a.layers.size() == 2 ? max_inter : 2 * max_inter));
                    if (a.workspaceElements() < min_ws || a.workspaceElements() > 3 * 65536)
                        return fail("invalid AOT workspace size");
                }
                auto previous=identities.emplace(a.sha256,&a);
                if(!previous.second) {
                    const auto &other=*previous.first->second;
                    const auto la = a.effectiveLayers(), lb = other.effectiveLayers();
                    if (la.size() != lb.size() ||
                        a.workspaceElements() != other.workspaceElements())
                        return fail("conflicting AOT identity");
                    for (std::size_t li = 0; li < la.size(); ++li) {
                        if (la[li].m != lb[li].m || la[li].inputs != lb[li].inputs ||
                            la[li].outputs != lb[li].outputs || la[li].alpha != lb[li].alpha ||
                            la[li].beta != lb[li].beta || la[li].trans_a != lb[li].trans_a ||
                            la[li].trans_b != lb[li].trans_b ||
                            la[li].activation != lb[li].activation ||
                            la[li].weights.size() != lb[li].weights.size() ||
                            la[li].bias.size() != lb[li].bias.size() ||
                            (!la[li].weights.empty() &&
                             std::memcmp(la[li].weights.data(), lb[li].weights.data(),
                                         la[li].weights.size() * sizeof(float))) ||
                            (!la[li].bias.empty() &&
                             std::memcmp(la[li].bias.data(), lb[li].bias.data(),
                                         la[li].bias.size() * sizeof(float))))
                            return fail("conflicting AOT identity");
                    }
                }
            }
        }
        for(const auto &t:p.tensors) {
            if (!identifier(t.name) || !tensorNames.insert(t.name).second || !element(t.element_type))
                return fail("invalid tensor name/element type or duplicate tensor");
            if (t.dynamic) {
                if (t.rank <= 0 || !t.values.empty())
                    return fail("invalid dynamic tensor declaration");
            } else {
                if (!tensorShape(t.shape, t.element_type) ||
                    (!t.values.empty() &&
                     static_cast<int64_t>(t.values.size()) != t.shape.elementCount()))
                    return fail("invalid tensor shape/initializer");
            }
            for(double v:t.values) {
                if(!std::isfinite(v)) return fail("non-finite tensor initializer");
                double limit=0;
                switch(t.element_type) {
                case sir::ElementType::Float32: limit=std::numeric_limits<float>::max(); break;
                case sir::ElementType::Float64: limit=std::numeric_limits<double>::max(); break;
                case sir::ElementType::Float16: limit=65504; break;
                case sir::ElementType::BFloat16: limit=3.3895313892515355e38; break;
                case sir::ElementType::Int4: limit=8; break;
                case sir::ElementType::Int8: limit=128; break;
                case sir::ElementType::UInt8:
                    if (v < 0 || v > 255 || std::trunc(v) != v)
                        return fail("tensor initializer is outside its exact element domain");
                    continue;
                case sir::ElementType::Int32: limit=2147483648.0; break;
                case sir::ElementType::Int64:
                    if (v < -9223372036854775808.0 || v >= 9223372036854775808.0 ||
                        std::trunc(v) != v)
                        return fail("tensor initializer is outside its exact element domain");
                    continue;
                case sir::ElementType::Bool:
                    if (v != 0.0 && v != 1.0)
                        return fail("tensor initializer is outside its exact element domain");
                    continue;
                default: return fail("unknown tensor element type");
                }
                bool integer=t.element_type==sir::ElementType::Int4||t.element_type==sir::ElementType::Int8||t.element_type==sir::ElementType::Int32;
                if(v < -limit || v > limit || (integer&&(v>=limit||std::trunc(v)!=v))) return fail("tensor initializer is outside its exact element domain");
            }
        }
        for(const auto &c:p.contracts) if(!identifier(c.name)||!contractNames.insert(c.name).second) return fail("duplicate/invalid contract");
        for(const auto &i:p.inferences) {
            std::vector<std::string> ins = i.input_tensor_names.empty() ? std::vector<std::string>{i.input_tensor_name} : i.input_tensor_names;
            std::vector<std::string> outs = i.output_tensor_names.empty() ? std::vector<std::string>{i.output_tensor_name} : i.output_tensor_names;
            if(!modelNames.count(i.model_name)||ins.empty()||outs.empty()) return fail("unresolved inference reference");
            const sir::ModelOp *model=nullptr;
            for(const auto &m:p.models) if(m.name==i.model_name) model=&m;
            auto findTensor=[&](const std::string &name)->const sir::TensorOp* {
                for(const auto &t:p.tensors) if(t.name==name) return &t;
                return nullptr;
            };
            for(const auto &n:ins) {
                const auto *t=findTensor(n);
                if(!t||!supportedTensorElement(t->element_type)) return fail("unresolved or unsupported inference input tensor");
            }
            for(const auto &n:outs) {
                const auto *t=findTensor(n);
                if(!t||!supportedTensorElement(t->element_type)) return fail("unresolved or unsupported inference output tensor");
            }
            if(ins.size()==1 && outs.size()==1) {
                const auto *input=findTensor(ins[0]), *output=findTensor(outs[0]);
                if(!input->dynamic && !output->dynamic &&
                   (input->element_type!=model->precision || output->element_type!=model->precision ||
                    input->shape.dims!=model->input_shape.dims || output->shape.dims!=model->output_shape.dims))
                    return fail("runtime inference requires matching model and tensor signatures");
            }
        }
        for(const auto &m:p.measurements) if(!contractNames.count(m.workload)) return fail("unresolved measurement contract");
        for(const auto &f:p.functions) {
            scopes.push_back({}); result=f.result; resultComposite=f.result_composite;
            for(const auto &v:f.parameters) if(!variable(v)||v.extent!=0||!scopes.back().emplace(v.name,v).second) return fail("invalid parameter");
            if(!stmt(f.body)) return false;
            scopes.pop_back();
        }
        scopes.push_back({}); result=T::Int32; resultComposite.clear();
        return stmt(p.body);
    }
};
}
bool verifySemanticIR(const semantic_ir::ProgramIR &program,std::string &error) {
    error.clear(); Verifier verifier{program,error}; return verifier.run();
}
}
