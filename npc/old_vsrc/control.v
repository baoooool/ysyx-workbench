module control(
    input [7:0] instruction,
    input [7:0] output_0,
    input [7:0] output_1,
    output output_en_0,
    output output_en_1,
    output [1:0] gpr_addr_r_0,
    output [1:0] gpr_addr_r_1,
    output [1:0] gpr_addr_w,
    output write_en,
    output [7:0] data
);

    parameter ADD = 2'b10;
    parameter BNER0 = 2'b11;
    parameter LI = 2'b01;

    wire [1:0] instruction_code;
    assign instruction_code = instruction[7:6];

    //output_en
    assign output_en_0 = ((instruction_code == ADD)|(instruction_code == BNER0));
    assign output_en_1 = ((instruction_code == ADD)|(instruction_code == BNER0));

    //write_en
    assign write_en = ((instruction_code == ADD)|(instruction_code == LI));

    //add_logic
    wire [7:0] add_result;
    assign add_result = output_0 + output_1;

    //data_logic
    wire [7:0] imm;
    assign imm = {4'b0,instruction[3:0]};
    MuxKey #(2, 2, 8) data_mux(
        .out(data),
        .key(instruction_code),
        .lut({2'b01,imm,2'b10,add_result})
    );

    //gpr_addr_logic
    wire [1:0] write_addr;
    assign write_addr = instruction[5:4];
    assign gpr_addr_w = write_addr;


    wire [1:0] rs_0;
    wire [1:0] rs_1;
    wire [1:0] rs_2;
    assign rs_0 = instruction[5:4];
    assign rs_1 = instruction[3:2];
    assign rs_2 = instruction[1:0];


    MuxKey #(2, 2, 2) addr_read_0_mux(
        .out(gpr_addr_r_0),
        .key(instruction_code),
        .lut({ADD,rs_1,BNER0,2'b0})
    );

    MuxKey #(2, 2, 2) addr_read_1_mux(
        .out(gpr_addr_r_1),
        .key(instruction_code),
        .lut({ADD,rs_2,BNER0,rs_0})
    );

endmodule
