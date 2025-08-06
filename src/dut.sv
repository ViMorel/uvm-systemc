module dut (
    input clk,
    input rst,
    output logic [1:0] count
);

    always @(posedge clk or posedge rst) begin
        if (rst) begin 
            count <= 2'b00;
        end else begin
            count <= count + 1;
            $display("Sim time is: %t", $realtime);
        end
    end

endmodule
