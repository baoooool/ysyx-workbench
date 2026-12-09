`timescale 10ns/1ps

module top(
    input clk,
    input rst_n,
    output wire [31:0] gpr,
    output wire [7:0] pc
);

    wire [7:0] new_pc;
    wire branch;

    wire [7:0] instruction;

    wire [7:0] output_0;
    wire [7:0] output_1;

    wire output_en_0;
    wire output_en_1;
    wire write_en;

    wire [1:0] gpr_addr_w;
    wire [1:0] gpr_addr_r_0;
    wire [1:0] gpr_addr_r_1;

    wire [7:0] data;

    get_instruction gi(
        .clk(clk),
        .rst_n(rst_n),
        .new_pc(new_pc),
        .branch(branch),
        .pc(pc)
    );

    branch b(
        .rs_val_1(output_0),
        .rs_val_2(output_1),
        .instruction(instruction),
        .pc(pc),
        .branch(branch),
        .new_pc(new_pc)
    );

    control ctl(
        .instruction(instruction),
        .output_0(output_0),
        .output_1(output_1),
        .output_en_0(output_en_0),
        .output_en_1(output_en_1),
        .gpr_addr_r_0(gpr_addr_r_0),
        .gpr_addr_r_1(gpr_addr_r_1),
        .gpr_addr_w(gpr_addr_w),
        .write_en(write_en),
        .data(data)
    );

    instruction_mem im(
        .pc(pc),
        .instruction(instruction)
    );

    execute ex(
        .rst_n(rst_n),
        .clk(clk),
        .output_en_0(output_en_0),
        .output_en_1(output_en_1),
        .gpr_addr_r_0(gpr_addr_r_0),
        .gpr_addr_r_1(gpr_addr_r_1),
        .gpr_addr_w(gpr_addr_w),
        .write_en(write_en),
        .data(data),
        .output_0(output_0),
        .output_1(output_1),
        .gpr_debug(gpr)
    );

endmodule
