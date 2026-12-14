`include "defines.vh"

module IFU(
    input clk,
    input rst_n,
    input [`XLEN-1:0] new_pc,
    output reg [`XLEN-1:0] pc
);

    always@(posedge clk) begin
        if(!rst_n) begin
            pc <= 0;
        end else begin
            pc <= new_pc;
        end
    end

endmodule
