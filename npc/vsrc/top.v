`timescale 1ns/1ps
`include "defines.vh"

module top (
    input clk,
    input rst_n,
    output [`XLEN-1:0] pc,
    output [`XLEN-1:0] gpr_out [0:`GPR_NUM-1]
); 
    wire [`INST_WIDTH-1:0] inst;

    wire [`GPR_ADDR_WIDTH-1:0] rs1_addr;
    wire [`GPR_ADDR_WIDTH-1:0] rs2_addr;
    wire [`GPR_ADDR_WIDTH-1:0] rd_addr;
    wire [`XLEN-1:0] imm;
    wire [1:0] ctl_exu;
    wire [1:0] ctl_wbu;
    wire [2:0] ctl_lsu;

    wire [`XLEN-1:0] rs1_val;
    wire [`XLEN-1:0] rs2_val;

    wire [`XLEN-1:0] mem_val;

    wire [`XLEN-1:0] alu_result;
    wire [`XLEN-1:0] gpr_wb_data;
    wire [`XLEN-1:0] new_pc;
    wire gpr_wb_en;

    IFU minirv_ifu(
        .clk(clk),
        .rst_n(rst_n),
        .new_pc(new_pc),
        .pc(pc),
        .inst(inst)
    );

    IDU minirv_idu(
        .inst(inst),
        .rs1_addr(rs1_addr),
        .rs2_addr(rs2_addr),
        .rd_addr(rd_addr),
        .imm(imm),
        .ctl_exu(ctl_exu),
        .ctl_wbu(ctl_wbu),
        .ctl_lsu(ctl_lsu)
    );

    GPR minirv_gpr(
        .clk(clk),
        .rst_n(rst_n),
        .rs1_addr(rs1_addr),
        .rs2_addr(rs2_addr),
        .rd_addr(rd_addr),
        .rs1_val(rs1_val),
        .rs2_val(rs2_val),
        .rd_val(gpr_wb_data),
        .gpr_out(gpr_out),
        .gpr_wb_en(gpr_wb_en)
    );

    EXU minirv_exu(
        .imm(imm),
        .rs1_val(rs1_val),
        .rs2_val(rs2_val),
        .ctl(ctl_exu),
        .alu_result(alu_result)
    );

    WBU minirv_wbu(
        .alu_result(alu_result),
        .pc(pc),
        .ctl(ctl_wbu),
        .new_pc(new_pc),
        .gpr_wb_data(gpr_wb_data),
        .gpr_wb_en(gpr_wb_en),
        .mem_val(mem_val)
    );

    LSU minirv_lsu(
        .clk(clk),
        .address(alu_result),
        .ctl(ctl_lsu),
        .rs2_val(rs2_val),
        .mem_val(mem_val)
    );

endmodule

