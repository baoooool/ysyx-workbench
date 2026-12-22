`include "defines.vh"

module IFU(
    input clk,
    input rst_n,
    input [`XLEN-1:0] new_pc,
    output reg [`XLEN-1:0] pc,
    output reg [`INST_WIDTH-1:0] inst
);

    import "DPI-C" function int pmem_read(input int raddr);

    always@(posedge clk) begin
        if(!rst_n) begin
            pc <= 32'h80000000;
        end else begin
            pc <= new_pc;
        end
    end

always @(*) begin
    if (!rst_n) begin
        inst = 32'h00000013;  // RV32I NOP
    end
    else begin
        inst = pmem_read(pc);
    end
end

endmodule
