`timescale 1ns/1ps

module fifo#(
    parameter DEPTH = 16,
    parameter WIDTH = 8
)(
    input rst_n,
    input clk,
    input wr_en,
    input [WIDTH - 1:0] wr_data,
    input rd_en,
    output reg [WIDTH - 1:0] rd_data,
    output full,
    output empty
);


    reg [$clog2(DEPTH):0] head;
    reg [$clog2(DEPTH):0] tail;
    reg [WIDTH - 1:0] mem [DEPTH - 1:0];

    assign full = (head[$clog2(DEPTH)] != tail[$clog2(DEPTH)])&(head[$clog2(DEPTH)-1:0] == tail[$clog2(DEPTH)-1:0]);
    assign empty = (head == tail); 

    wire wr_ac = ~full & wr_en;
    wire rd_ac = ~empty & rd_en;

    //write
    always@(posedge clk) begin
        if(!rst_n) begin
            head <= 0;
        end else if(wr_ac) begin
            head <= head + 1;
            mem[head[$clog2(DEPTH)-1:0]] <= wr_data;
        end else begin
            head <= head;
        end
    end

    //read
    always@(posedge clk) begin
        if(!rst_n) begin
            tail <= 0;
        end else if(rd_ac) begin
            tail <= tail + 1;
            rd_data <= mem[tail[$clog2(DEPTH)-1:0]];
        end else begin
            tail <= tail;
        end
    end

endmodule
