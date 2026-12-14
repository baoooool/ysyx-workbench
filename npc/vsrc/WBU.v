`include "defines.vh"

module WBU(
    input [`XLEN-1:0] alu_result,
    input [`XLEN-1:0] pc,
    input [1:0] ctl,
    output [`XLEN-1:0] new_pc,
    output [`XLEN-1:0] gpr_wb_data
);

    parameter BRANCH = 2'b01;
    parameter GPR_WRITE_BACK = 2'b10;

    wire [`XLEN-1:0] new_pc_norm;
    assign new_pc_norm = pc + `PC_STRIDE;

    MuxKeyWithDefault #(
        .NR_KEY(2),
        .KEY_LEN(2),
        .DATA_LEN(`XLEN)
    ) new_pc_select (
        .key(ctl),
        .out(new_pc),
        .default_out(new_pc_norm),
        .lut({
            BRANCH, alu_result[`XLEN-1:1], 1'b0,
            GPR_WRITE_BACK, new_pc_norm
        })
    );

    MuxKey #(
        .NR_KEY(2),
        .KEY_LEN(2),
        .DATA_LEN(`XLEN)
    ) gpr_wb_data_select (
        .key(ctl),
        .out(gpr_wb_data),
        .lut({
            BRANCH, new_pc_norm,
            GPR_WRITE_BACK, alu_result
        })
    );

endmodule
