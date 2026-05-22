add_executable(bench_example example.cpp)
target_link_libraries(bench_example PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_example PRIVATE -O3)

add_executable(bench_xy xy.cpp)
target_link_libraries(bench_xy PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_xy PRIVATE -O3)

add_executable(bench_sx sx.cpp)
target_link_libraries(bench_sx PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_sx PRIVATE -O3)

add_executable(bench_ex ex.cpp)
target_link_libraries(bench_ex PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_ex PRIVATE -O3)

add_executable(bench_tko tko.cpp)
target_link_libraries(bench_tko PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_tko PRIVATE -O3)

add_executable(bench_tkofd tkofd.cpp)
target_link_libraries(bench_tkofd PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_tkofd PRIVATE -O3)

add_executable(bench_tkd tkd.cpp)
target_link_libraries(bench_tkd PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_tkd PRIVATE -O3)

add_executable(bench_tkdfo tkdfo.cpp)
target_link_libraries(bench_tkdfo PRIVATE bench-rcost-ctr bench-lib)
target_compile_options(bench_tkdfo PRIVATE -O3)
