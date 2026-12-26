@echo off

rem [Benchmark Chaining] CTIME: 5 minutes, 22.734 seconds (bench.ctm)
rem [Benchmark Chaining + Prime] CTIME: 5 minutes, 19.047 seconds (bench.ctm)
rem [Benchmark Open Addressing] CTIME: 7 minutes, 3.672 seconds (bench.ctm)
rem [Benchmark Open Addressing + Prime] CTIME: 10 minutes, 18.859 seconds (bench.ctm)
rem [Benchmark Open Addressing + Store 32] CTIME: 3 minutes, 41.250 seconds (bench.ctm)
rem [Benchmark Open Addressing + Prime + Store 32] CTIME: 8 minutes, 30.172 seconds (bench.ctm)

<nul set /p "=[Benchmark Chaining] "
call hash_benchmark.bat build\hash_ch bench\results_chain.txt

<nul set /p "=[Benchmark Chaining + Prime] "
call hash_benchmark.bat build\hash_ch_p bench\results_chain_prime_.txt

<nul set /p "=[Benchmark Open Addressing] "
call hash_benchmark.bat build\hash_oa bench\results_open.txt

<nul set /p "=[Benchmark Open Addressing + Prime] "
call hash_benchmark.bat build\hash_oa_p bench\results_open_prime.txt

<nul set /p "=[Benchmark Open Addressing + Store 32] "
call hash_benchmark.bat build\hash_oa_s bench\results_open_store.txt

<nul set /p "=[Benchmark Open Addressing + Prime + Store 32] "
call hash_benchmark.bat build\hash_oa_ps bench\results_open_prime_store.txt