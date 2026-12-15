# CMake generated Testfile for 
# Source directory: /home/tpan/tpan_project/stm32_rtos/stm32_rtos_project
# Build directory: /home/tpan/tpan_project/stm32_rtos/stm32_rtos_project/build_host
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(host_sim_smoke "/home/tpan/tpan_project/stm32_rtos/stm32_rtos_project/build_host/host_sim" "--smoke")
set_tests_properties(host_sim_smoke PROPERTIES  _BACKTRACE_TRIPLES "/home/tpan/tpan_project/stm32_rtos/stm32_rtos_project/CMakeLists.txt;14;add_test;/home/tpan/tpan_project/stm32_rtos/stm32_rtos_project/CMakeLists.txt;0;")
add_test(moving_average_filter "/home/tpan/tpan_project/stm32_rtos/stm32_rtos_project/build_host/moving_average_test")
set_tests_properties(moving_average_filter PROPERTIES  _BACKTRACE_TRIPLES "/home/tpan/tpan_project/stm32_rtos/stm32_rtos_project/CMakeLists.txt;20;add_test;/home/tpan/tpan_project/stm32_rtos/stm32_rtos_project/CMakeLists.txt;0;")
