#include <uvm>            // removes <uvm.h> deprecation warning
#include "Vdut.h"         // Verilated DUT
#include "verilated.h"
#include "verilated_vcd_sc.h"

using namespace uvm;
using namespace sc_core;  // for sc_signal, wait, SC_NS
using namespace sc_dt;    // for sc_uint

// VIP interface
SC_MODULE(vip_if) {
    sc_signal<bool> clk;
    sc_signal<bool> rst;
    sc_signal<unsigned int> count;  // Match Verilator port type

    SC_CTOR(vip_if) {
        SC_THREAD(clock_gen);
    }

    void clock_gen() {
        while (true) {
            clk.write(0);
            wait(5, SC_NS); // 10ns period
            clk.write(1);
            wait(5, SC_NS);
        }
    }
};

// ------------------- my_test -------------------
class my_test : public uvm_test {
public:
    UVM_COMPONENT_UTILS(my_test);

    using uvm_test::uvm_test; // inherit constructor

    virtual ~my_test() override {}

    // Must define these to generate vtable
    virtual void build_phase(uvm_phase& phase) override;
    virtual void run_phase(uvm_phase& phase) override;
};

// Provide definitions to generate the vtable
void my_test::build_phase(uvm_phase& phase) {
    uvm_test::build_phase(phase);
    UVM_INFO("MY_TEST", "Build phase executed", UVM_LOW);
}

void my_test::run_phase(uvm_phase& phase) {
    phase.raise_objection(this); // Keep simulation alive

    UVM_INFO("MY_TEST", "Run phase starting", UVM_LOW);

    for (int i = 0; i < 5; i++) {
        sc_core::wait(10, SC_NS); // Now SystemC time can advance
        //UVM_INFO("MY_TEST",
        //         ("Tick... time=" + sc_core::sc_time_stamp().to_string()).c_str(),
        //         UVM_LOW);
    }

    UVM_INFO("MY_TEST", "Run phase finished", UVM_LOW);

    phase.drop_objection(this); // Allow simulation to end
}

// ------------------- uvm_trace -------------------
class uvm_trace : public uvm_component {
public:
    UVM_COMPONENT_UTILS(uvm_trace);

    Vdut* dut;                  // DUT pointer
    VerilatedVcdSc* tfp;        // Trace pointer

    // 1-arg constructor for factory
    uvm_trace(uvm_component_name name)
        : uvm_component(name), dut(nullptr), tfp(nullptr) {}

    // 2-arg constructor for manual use
    uvm_trace(uvm_component_name name, Vdut* dut_ptr)
        : uvm_component(name), dut(dut_ptr), tfp(nullptr) {}

    virtual ~uvm_trace() override; // out-of-line to emit vtable

    void start_of_simulation() override {
        Verilated::traceEverOn(true);
        tfp = new VerilatedVcdSc;
        if (dut) {
            dut->trace(tfp, 99);
            tfp->open("wave.vcd");
        }
    }

    void end_of_simulation() override {
        if (tfp) {
            tfp->flush();
            tfp->close();
            delete tfp;
            tfp = nullptr;
        }
    }
};

// Define destructor outside class to force vtable emission
uvm_trace::~uvm_trace() {}

// ------------------- sc_main -------------------
int sc_main(int argc, char* argv[]) {
    vip_if* vif = new vip_if("vif");

    Vdut* dut_inst = new Vdut("dut_inst");
    dut_inst->clk(vif->clk);
    dut_inst->rst(vif->rst);
    dut_inst->count(vif->count);


    // Register VIP in config DB
    uvm_config_db<vip_if*>::set(uvm_root::get(), "*", "vif", vif);

    // Create tracer manually (optional)
    uvm_trace* tracer = new uvm_trace("tracer", dut_inst);

    // 2. Initialize reset signal
    vif->rst.write(1);

    // 3. Schedule a reset release using a SystemC thread
    sc_spawn([vif]() {
        wait(20, SC_NS);
        vif->rst.write(0);
    });

    // Run UVM test
    uvm::run_test("my_test");
    return 0;
}
