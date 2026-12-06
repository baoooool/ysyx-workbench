`timescale 1ns/1ps
//counter's max = FF

module ps2_decoder(
    input clk,
    input rst_n,
    input [7:0] data,
    input fifo_empty,
    output reg rd_en,
    output reg [7:0] counter_seg,
    output reg [7:0] ascii_seg
);

    parameter IDLE = 2'b00;
    parameter DIS = 2'b01;
    parameter CLC = 2'b10;

    reg [1:0] current_state;
    reg [1:0] next_state;

//get data logic
    reg [7:0] buffer;
    reg rd_en_1;
    reg buffer_update;
    reg f0_sig;

    //rd_en
    always@(posedge clk)begin
        if(!rst_n) begin
            rd_en <= 0;
        end else if(!fifo_empty) begin
            rd_en <= 1;
        end else begin
            rd_en <= 0;
        end
    end

    always@(posedge clk) begin
        if(!rst_n) begin
            rd_en_1 <= 0;
        end else begin
            rd_en_1 <= rd_en;
        end
    end

    //buffer update
    always@(posedge clk) begin
        if(!rst_n) begin
            buffer <= 0;
            buffer_update <= 0;
        end else if(rd_en_1 && data != 8'hF0) begin
            buffer <= data;
            buffer_update <= 1;
        end else begin
            buffer <= buffer;
            buffer_update <= 0;
        end
    end 

    //f0_sig
    always@(posedge clk) begin
        if(!rst_n) begin
            f0_sig <= 0;
        end else if(rd_en_1 && data == 8'hF0) begin
            f0_sig <= 1;
        end else begin
            f0_sig <= 0;
        end
    end

    //counter_seg
    always@(posedge clk) begin
        if(!rst_n) begin
            counter_seg <= 0;
        end else if(current_state == IDLE && buffer_update) begin
            counter_seg <= counter_seg + 1;
        end else begin
            counter_seg <= counter_seg;
        end
    end

    //ascii_convert
    always@(posedge clk) begin
        if(!rst_n) begin
            ascii_seg <= 0;
        end else if(current_state == IDLE && buffer_update) begin
            ascii_seg <= buffer;
        end else if(current_state == DIS) begin
            ascii_seg <= ascii_seg;
        end else begin
            ascii_seg <= 0;
        end
    end
    

//state change logic
    always@(posedge clk) begin
        if(!rst_n) begin
            current_state <= IDLE;
        end else begin
            current_state <= next_state;
        end
    end

    always@(*) begin
        case (current_state)
            default: next_state = IDLE;
            IDLE:begin
                    if(buffer_update) begin
                        next_state = DIS;
                    end else begin
                        next_state = current_state;
                    end
            end
            DIS:begin
                    if(f0_sig) begin
                        next_state = CLC;
                    end else begin
                        next_state = current_state;
                    end
            end
            CLC:begin
                    if(buffer_update) begin
                        next_state = IDLE;
                    end else begin
                        next_state = current_state;
                    end
            end
        endcase
    end

endmodule
