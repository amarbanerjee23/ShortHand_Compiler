# Optdigits wall-energy experiment results

## Local correctness and timing

The complete schedule ran on AMD EPYC 9V74 80-Core Processor. The 84 arm windows contained 4,368 measured process launches and 446,806,080 verified predictions. Repeated evaluations used the same 1,797 held-out images. Every launch returned the expected vector and checksum. This host exposed no AC or package-energy channel. The local J/inference value is unavailable.

| Implementation | 20 passes, median ms/launch | 500 passes, median ms/launch |
| --- | ---: | ---: |
| shorthand | 17.801 | 322.735 |
| shorthand_repeat | 17.841 | 322.182 |
| c11 | 17.801 | 319.236 |
| cpp17 | 27.699 | 336.930 |
| rust | 18.048 | 320.198 |
| go | 22.704 | 439.297 |
| python_numpy | 96.405 | 178.788 |

Each median uses six block averages. Launch time includes validation in the Python harness. The two Shorthand arms execute the identical binary.

[Verified local windows](local-windows.csv) · [Protocol and independent physical control](../../wall_meter/README.md)
