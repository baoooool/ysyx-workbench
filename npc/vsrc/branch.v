module branch (
    input [7:0] rs_val_1,
    input [7:0] rs_val_2,
    input [7:0] instruction,
    input [7:0] pc,
    output branch,
    output [7:0] new_pc
);

    wire [1:0] instruction_code;
    wire [7:0] offset;
    assign instruction_code = instruction[7:6];
    assign offset = {{4{instruction[3]}}, instruction[3:0]};

    //branch 
    assign branch = (instruction_code == 2'b11) && (rs_val_1 != rs_val_2);
    assign new_pc = pc + offset;

endmodule
