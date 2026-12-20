"""Independent strict-FP baseline for the dense classifier contract (C11/C++17)."""

from plans import validate, extent


def expert(g, passes, blas=False, *, from_chars=False, tiled=False):
    validate(g)
    extent(passes, 10000)
    rows, width = g["rows"], g["inputs"]
    widest = max(width, *(len(l["bias"]) for l in g["layers"]))
    declarations, kernel = [], []
    for i, layer in enumerate(g["layers"]):
        n = len(layer["bias"])
        for name, constants in (("w", layer["weights"]), ("b", layer["bias"])):
            values = ", ".join(float(x).hex() for x in constants)
            declarations.append(f"static const double {name}{i}[] = {{{values}}};")
        kernel.append(f"for (int j=0;j<{n};++j) dst[j]=b{i}[j];")
        if tiled:
            if blas:
                raise ValueError("choose one kernel")
            # Fixed register blocks. Keep the exact reduction order for each
            # class. Emit the final partial block without padding the model.
            for start in range(0, n, 8):
                stop = min(n, start+8)
                kernel.append("{")
                for j in range(start, stop):
                    kernel.append(f"double s{j}=b{i}[{j}];")
                kernel.append(f"for(int k=0;k<{width};++k) {{")
                for j in range(start, stop):
                    kernel.append(f"s{j}+=src[k]*w{i}[k*{n}+{j}];")
                kernel.append("}")
                for j in range(start, stop):
                    kernel.append(f"dst[{j}]=s{j};")
                kernel.append("}")
        elif blas:
            # GEMV on the transposed row-major weight matrix. beta=1 adds
            # bias; output parity decides eligibility for library arithmetic.
            kernel.append(
                f"cblas_dgemv(CblasRowMajor,CblasTrans,{width},{n},1.0,w{i},{n},src,1,1.0,dst,1);"
            )
        else:
            kernel.append(
                f"for (int k=0;k<{width};++k) for (int j=0;j<{n};++j) dst[j]+=src[k]*w{i}[k*{n}+j];"
            )
        if layer["relu"]:
            kernel.append(f"for (int j=0;j<{n};++j) if (dst[j]<0) dst[j]=0;")
        kernel.append("{double *tmp=src; src=dst; dst=tmp;}")
        width = n
    inputs = g["inputs"]
    includes = "#include <cblas.h>\n" if blas else ""
    result = (
        includes
        + """
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
/* Inline integer fast path for the integer-valued digit inputs; decimal
   and exponent tokens use strtod, including signed zero. */
static double number(void) {
    int c=getc_unlocked(stdin);
    while(c!=EOF && isspace(c)) c=getc_unlocked(stdin);
    char token[128]; int n=0, small=1; unsigned v=0;
    while(c!=EOF && !isspace(c)) {
        if(n==127) exit(3);
        token[n++]=(char)c;
        if(c>='0' && c<='9' && n<=8) v=v*10u+(unsigned)(c-'0'); else small=0;
        c=getc_unlocked(stdin);
    }
    if(!n) exit(3);
    if(small) return (double)v;
    token[n]=0;
    char *end; double x=strtod(token,&end);
    if(*end || !isfinite(x)) exit(3);
    return x;
}
"""
        + "\n".join(declarations)
        + f"""
static int classify(const double *raw) {{
    double a[{widest}], b[{widest}], *src=a, *dst=b;
    for(int k=0;k<{inputs};++k) src[k]=raw[k]/{float(g["divisor"]).hex()};
    {chr(10).join(kernel)}
    int best=0;
    for(int j=1;j<{width};++j) if(src[j]>src[best]) best=j;
    return best;
}}
int main(void) {{
    if(number()!={passes}) return 3;
    static double raw[{rows if passes > 1 else 1}][{inputs}];
    int pred[{rows}], sum=0;
    if({passes}>1) for(int i=0;i<{rows};++i) for(int k=0;k<{inputs};++k) raw[i][k]=number();
    for(int t=0;t<{passes};++t) for(int i=0;i<{rows};++i) {{
        int j=(i+t)%{rows};
        if({passes}==1) {{ j=0; for(int k=0;k<{inputs};++k) raw[0][k]=number(); }}
        pred[i]=classify(raw[j]); sum+=pred[i];
    }}
    for(int i=0;i<{rows};++i) printf("%d\\n",pred[i]);
    printf("%d\\n",sum);
    return 0;
}}
"""
    )
    if from_chars:
        start = result.index("    if(small) return")
        end = result.index("    return x;", start)
        result = "#include <charconv>\n" + result[:start] + """
    double x;
    auto r=std::from_chars(token, token+n, x);
    if(r.ec!=std::errc{} || r.ptr!=token+n || !isfinite(x)) exit(3);
""" + result[end:]
    return result
