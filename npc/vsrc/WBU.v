`include "defines.vh"

module WBU(
    input [`XLEN-1:0] alu_result,
    input [`XLEN-1:0] pc,
    input [1:0] ctl,
    input [`XLEN-1:0] mem_val,
    output [`XLEN-1:0] new_pc,
    output [`XLEN-1:0] gpr_wb_data,
    output gpr_wb_en
);

    parameter BRANCH = 2'b01;
    parameter GPR_WRITE_BACK_ALU = 2'b10;
    parameter GPR_WRITE_BACK_MEM = 2'b11;

    wire [`XLEN-1:0] new_pc_norm;
    assign new_pc_norm = pc + `PC_STRIDE;

    assign gpr_wb_en = (ctl == GPR_WRITE_BACK_ALU || ctl == GPR_WRITE_BACK_MEM);

    MuxKeyWithDefault #(
        .NR_KEY(3),
        .KEY_LEN(2),
        .DATA_LEN(`XLEN)
    ) new_pc_select (
        .key(ctl),
        .out(new_pc),
        .default_out(new_pc_norm),
        .lut({
            BRANCH, alu_result[`XLEN-1:2], 2'b00,
            GPR_WRITE_BACK_ALU, new_pc_norm,
            GPR_WRITE_BACK_MEM, new_pc_norm
        })
    );

    MuxKey #(
        .NR_KEY(3),
        .KEY_LEN(2),
        .DATA_LEN(`XLEN)
    ) gpr_wb_data_select (
        .key(ctl),
        .out(gpr_wb_data),
        .lut({
            BRANCH, new_pc_norm,
            GPR_WRITE_BACK_ALU, alu_result,
            GPR_WRITE_BACK_MEM, mem_val
        })
    );

endmodule
