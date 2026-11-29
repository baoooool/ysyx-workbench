`timescale  1ns/1ps

module ps2_receiver(
    input clk,
    input ps2_clk,
    input ps2_data,
    input rst_n,
    output reg data_valid,
    output reg [7:0] data
);

    parameter IDLE = 2'b00;
    parameter DATA = 2'b01;
    parameter CHECK = 2'b10;
    parameter STOP = 2'b11;

//state
    reg [1:0] current_state;
    reg [1:0] next_state;

    always@(posedge clk) begin
        if(!rst_n) begin
            current_state <= IDLE;
        end else begin
            current_state <= next_state;
        end
    end

//ps2_clk_negedge
    reg old_ps2_clk_0;
    reg old_ps2_clk_1;
    reg old_ps2_clk_2;
    wire ps2_clk_negedge;

    always@(posedge clk) begin
        if(!rst_n) begin
            old_ps2_clk_0 <= 1;
            old_ps2_clk_1 <= 1;
            old_ps2_clk_2 <= 1;
        end else begin
            old_ps2_clk_0 <= ps2_clk;
            old_ps2_clk_1 <= old_ps2_clk_0;
            old_ps2_clk_2 <= old_ps2_clk_1;
        end
    end

    assign ps2_clk_negedge = (old_ps2_clk_2 == 1)&&(old_ps2_clk_1 == 0);

//bit cnt
    reg [3:0] bit_cnt;
    always@(posedge clk) begin
        if(!rst_n) begin
            bit_cnt <= 0;
        end else if(current_state == IDLE) begin
            bit_cnt <= 0;
        end else begin
            if(ps2_clk_negedge) begin
                bit_cnt <= bit_cnt + 1;
            end else begin
                bit_cnt <= bit_cnt;
            end
        end
    end

//buffer
    reg [8:0] buffer;
    wire sample_en;
    assign sample_en = ((current_state == DATA) || (current_state == CHECK)) && ps2_clk_negedge;

    always@(posedge clk) begin
        if(!rst_n) begin
            buffer <= 0;
        end else if(sample_en) begin
            buffer[bit_cnt] <= ps2_data;
        end 
    end

//parity_check
    wire parity_check = (^buffer) && (current_state == STOP);

//output logic
    always@(posedge clk) begin
        if(!rst_n) begin
            data <= 0;
            data_valid <= 0;
        end else if(parity_check && ps2_clk_negedge && ps2_data) begin
            data <= buffer[7:0];
            data_valid <= 1;
        end else begin
            data <= 0;
            data_valid <= 0;
        end
    end

//state change
    always@(*) begin
        if(!rst_n) begin
            next_state = IDLE;
        end else begin
            case(current_state)
                default: next_state = IDLE;
                IDLE: begin
                    if(ps2_clk_negedge && ps2_data == 0) begin
                        next_state = DATA;
                    end else begin
                        next_state = current_state;
                    end
                end
                DATA:begin
                    if(bit_cnt >= 8) begin
                        next_state = CHECK;
                    end else begin
                        next_state = current_state;
                    end
                end
                CHECK:begin
                    if(bit_cnt >= 9) begin
                        next_state = STOP;
                    end else begin
                        next_state = current_state;
                    end
                end
                STOP:begin
                    if(bit_cnt >= 10) begin
                        next_state = IDLE;
                    end else begin
                        next_state = current_state;
                    end
                end
            endcase
        end
    end

endmodule
