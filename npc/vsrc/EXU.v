`include "defines.vh"

module EXU(
    input [`XLEN-1:0] imm,
    input [`XLEN-1:0] rs1_val,
    input [`XLEN-1:0] rs2_val,
    input [1:0] ctl,
    output [`XLEN-1:0] alu_result
);

    localparam OP_RS_NUM = 3;
    localparam OP_RS_WIDTH = 2;

    wire [`XLEN-1:0] op1;
    wire [`XLEN-1:0] op2;

    localparam IMM_RS1 = 2'b01;
    localparam RS1_RS2 = 2'b10;
    localparam IMM_ZERO =2'b11;
    
    assign alu_result = op1 + op2;

    MuxKey #(
        .NR_KEY(OP_RS_NUM),
        .KEY_LEN(OP_RS_WIDTH),
        .DATA_LEN(`XLEN)
    ) op1_select (
        .key(ctl),
        .out(op1),
        .lut({IMM_RS1,imm,RS1_RS2,rs1_val,IMM_ZERO,imm})
    );

    MuxKey #(
        .NR_KEY(OP_RS_NUM),
        .KEY_LEN(OP_RS_WIDTH),
        .DATA_LEN(`XLEN)
    ) op2_select (
        .key(ctl),
        .out(op2),
        .lut({IMM_RS1,rs1_val,RS1_RS2,rs2_val,IMM_ZERO,32'b0})
    );


endmodule
