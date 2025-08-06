cmake_minimum_required(VERSION 3.12)
project(UVM_SystemC_Testbench)

if(NOT DEFINED ENV{UVM_SYSC})
    message(ERROR ": Please set UVM_SYSC to the directory with systemc and uvm-systemc")
else()
    set(UVM_SYSC $ENV{UVM_SYSC})
    message(STATUS "Using UVM_SYSC at ${UVM_SYSC}")
endif()

# ---- Local library paths ----
set(SYSTEMC_HOME "${UVM_SYSC}/systemc")
set(UVM_SYSTEMC_HOME "${UVM_SYSC}/uvm-systemc")

# Static UVM-SystemC library to avoid path/ABI issues
set(UVM_SYSTEMC_LIB "${UVM_SYSC}/uvm-systemc/lib-linux64/libuvm-systemc.so")
#set(CMAKE_CXX_STANDARD 17)
#set(CMAKE_CXX_STANDARD_REQUIRED ON)
#set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT DEFINED ENV{VERILATOR_ROOT})
    set(VERILATOR_ROOT "${UVM_SYSC}/verilator")
    message(ERROR "Please set your VERILATOR_ROOT")
else()
    message(STATUS "Using VERILATOR_ROOT  at $ENV{VERILATOR_ROOT}")
    set(VERILATOR_ROOT $ENV{VERILATOR_ROOT})
endif()    
#add_definitions(-D_GLIBCXX_USE_CXX11_ABI=1)

# ---- Include directories ----
include_directories(
    ${SYSTEMC_HOME}/include
    ${UVM_SYSTEMC_HOME}/include
)

# ---- Library directories ----
link_directories(
    ${UVM_SYSTEMC_HOME}/lib-linux64
    ${SYSTEMC_HOME}/lib-linux64
)

# ---- Find Verilator ----
find_package(Verilator REQUIRED HINTS $ENV{VERILATOR_ROOT} ${VERILATOR_ROOT})

# ---- Find Boost ----
find_package(Boost REQUIRED COMPONENTS program_options)

# ---- DUT: Verilate the SystemVerilog source ----
add_library(dut)
verilate(dut SYSTEMC TRACE SOURCES src/dut.sv)
verilator_link_systemc(dut)

# ---- Testbench executable ----
add_executable(sim tb/testbench.cpp)

# Use ABI=1 (std::__cxx11::string) to match your rebuild
#target_compile_definitions(sim PRIVATE _GLIBCXX_USE_CXX11_ABI=1)

# Link order: DUT → UVM (static) → SystemC → Boost
#target_link_libraries(sim PRIVATE dut)
#target_link_libraries(sim PRIVATE uvm-systemc)
#target_link_libraries(sim PRIVATE ${Boost_LIBRARIES})
target_link_libraries(sim PRIVATE
    dut
    -Wl,--whole-archive ${UVM_SYSTEMC_LIB} -Wl,--no-whole-archive
    ${SYSTEMC_HOME}/lib-linux64/libsystemc.so
    ${BOOST_LIBRARIES}
    pthread
)
# ---- Enable CTest ----
enable_testing()
add_test(NAME "test1" COMMAND sim)
