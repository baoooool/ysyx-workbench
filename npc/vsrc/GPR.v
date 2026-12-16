`include "defines.vh"

module GPR(
    input clk,
    input rst_n,
    input [`GPR_ADDR_WIDTH-1:0] rs1_addr,
    input [`GPR_ADDR_WIDTH-1:0] rs2_addr,
    input [`GPR_ADDR_WIDTH-1:0] rd_addr,
    output [`XLEN-1:0] rs1_val,
    output [`XLEN-1:0] rs2_val,
    input [`XLEN-1:0] rd_val,
    input gpr_wb_en,
    output [`XLEN-1:0] gpr_out [0:`GPR_NUM-1] //DEBUG
);

    reg [`XLEN-1:0] gpr [0:`GPR_NUM-2];

    wire [`XLEN-1:0] gpr_val [0:`GPR_NUM-1];
    assign gpr_val[0] = 0;
    generate
        for(genvar  i = 1; i <= `GPR_NUM -1; i++) begin : gen_gpr_val
            assign gpr_val[i] = gpr[i-1]; 
        end
    endgenerate

//debug
    generate
        for(genvar  i = 0; i <= `GPR_NUM -1; i++) begin : gen_gpr_out
            assign gpr_out[i] = gpr_val[i]; 
        end
    endgenerate


//input
    always@(posedge clk) begin
        if(!rst_n) begin
            for(integer i = 0; i <=`GPR_NUM - 2; i++) begin
                gpr[i] <= 0;
            end
        end else if (rd_addr != 0 && gpr_wb_en) begin
            gpr[rd_addr - 1] <= rd_val;
        end
    end

// output: GPR read ports

localparam PAIR_LEN = `GPR_ADDR_WIDTH + `XLEN;

// GPR查找表
wire [`GPR_NUM*PAIR_LEN-1:0] gpr_lut;

generate
    for(genvar i = 0; i < `GPR_NUM; i = i + 1) begin : gen_gpr_lut

        wire [`GPR_ADDR_WIDTH-1:0] key;

        // 当前寄存器的地址
        assign key = i;

        // 每个表项由 {寄存器地址, 寄存器数据} 组成
        assign gpr_lut[i*PAIR_LEN +: PAIR_LEN] = {
            key,
            gpr_val[i]
        };

    end
endgenerate


// read port 1
MuxKey #(
    .NR_KEY(`GPR_NUM),
    .KEY_LEN(`GPR_ADDR_WIDTH),
    .DATA_LEN(`XLEN)
) rs1_val_select (
    .key(rs1_addr),
    .out(rs1_val),
    .lut(gpr_lut)
);


// read port 2
MuxKey #(
    .NR_KEY(`GPR_NUM),
    .KEY_LEN(`GPR_ADDR_WIDTH),
    .DATA_LEN(`XLEN)
) rs2_val_select (
    .key(rs2_addr),
    .out(rs2_val),
    .lut(gpr_lut)
);


endmodule
