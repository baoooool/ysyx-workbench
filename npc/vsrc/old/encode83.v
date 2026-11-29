`timescale 1ns/1ps

module encode83 (
    input [7:0] x,
    output reg [2:0] y,
    output valid_input
);
    integer i;

    always@(x) begin
        y = 0;
        valid_input = 0;
        for(i = 0;i < 8; i = i+1) begin
            if(x[i] == 1) y = i[2:0]; valid_input = 1;
        end 
    end
endmodule
