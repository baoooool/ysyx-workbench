module execute(
    input rst_n,
    input clk,
    input output_en_0,
    input output_en_1,
    input [1:0] gpr_addr_r_0,
    input [1:0] gpr_addr_r_1,
    input [1:0] gpr_addr_w,
    input write_en,
    input [7:0] data,
    output [7:0] output_0,
    output [7:0] output_1,
    output [31:0] gpr_debug
);

    reg [7:0] gpr [0:3];
    assign output_0 = output_en_0 ? gpr[gpr_addr_r_0] : 8'b0;
    assign output_1 = output_en_1 ? gpr[gpr_addr_r_1] : 8'b0;

    assign gpr_debug = {gpr[3],gpr[2],gpr[1],gpr[0]};

    integer i;

    always@(posedge clk) begin
        if(!rst_n) begin
            for(i = 0; i < 4; i = i + 1) begin
                gpr[i] <= 8'b0;
            end    
        end else if(write_en) begin
                gpr[gpr_addr_w] <= data;
        end    
    end

            
endmodule
