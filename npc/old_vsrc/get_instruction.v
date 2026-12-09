
module get_instruction(
    input clk,
    input rst_n,
    input [7:0] new_pc,
    input branch,
    output reg [7:0] pc
);

    always@(posedge clk) begin
        if(!rst_n) begin
            pc <= 0;
        end else if (branch) begin
            pc <= new_pc;
        end else begin
            pc <= pc + 1;
        end
    end

endmodule
