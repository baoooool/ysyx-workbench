module instruction_mem (
    input [7:0] pc,
    output [7:0] instruction
);
    reg [7:0] mem [0:255];
    assign instruction = mem[pc];

    initial begin
        $readmemh("resource/program.hex", mem);
    end

endmodule
