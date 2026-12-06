`timescale 1ns/1ps

module seg_driver (
    input  [3:0] val,
    input        en,
    output [7:0] seg
);

    // 扩展为16个元素，分别对应0~F
    wire [7:0] segs [0:15];

    // 0~7：保留原来的编码
    assign segs[0] = 8'b11111101;
    assign segs[1] = 8'b01100000;
    assign segs[2] = 8'b11011010;
    assign segs[3] = 8'b11110010;
    assign segs[4] = 8'b01100110;
    assign segs[5] = 8'b10110110;
    assign segs[6] = 8'b10111110;
    assign segs[7] = 8'b11100000;

    // 8~F：新增编码
    assign segs[8]  = 8'b11111110;  // 8
    assign segs[9]  = 8'b11110110;  // 9
    assign segs[10] = 8'b11101110;  // A
    assign segs[11] = 8'b00111110;  // b
    assign segs[12] = 8'b10011100;  // C
    assign segs[13] = 8'b01111010;  // d
    assign segs[14] = 8'b10011110;  // E
    assign segs[15] = 8'b10001110;  // F

    // 根据使能信号选择输出
    assign seg = en ? ~segs[val] : 8'b00000000;

endmodule

