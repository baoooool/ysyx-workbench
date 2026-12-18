`include "defines.vh"

module IDU(
    input [`INST_WIDTH-1:0] inst,
    output [`GPR_ADDR_WIDTH-1:0] rs1_addr,
    output [`GPR_ADDR_WIDTH-1:0] rs2_addr,
    output [`GPR_ADDR_WIDTH-1:0] rd_addr,
    output [`XLEN-1:0] imm,
    output reg [1:0] ctl_wbu,
    output reg [1:0] ctl_exu,
    output reg [2:0] ctl_lsu
);

    import "DPI-C" function void ebreak();

    localparam NONE = 2'b00;
    localparam I_TYPE = 2'b01;
    localparam U_TYPE = 2'b10;
    localparam S_TYPE = 2'b11;

    wire [19:0] imm_31_12;
    wire [11:0] imm_11_0;
    wire [6:0] opcode;
    wire [2:0] funct3;
    reg [1:0] imm_ctl;
    wire [6:0] imm_11_5;
    wire [4:0] imm_4_0;

    wire [`XLEN-1:0] ext_imm_11_0;
    wire [`XLEN-1:0] ext_imm_31_12;
    wire [`XLEN-1:0] s_imm;

    assign imm_31_12 = inst[31:12]; 
    assign imm_11_0 = inst[31:20];
    assign imm_11_5 = inst[31:25];
    assign opcode = inst[6:0];
    assign funct3 = inst[14:12];
    assign rs1_addr = inst[19:15];
    assign rs2_addr = inst[24:20];
    assign rd_addr = inst[11:7];
    assign imm_4_0 = inst[11:7];

    //assign addi = (opcode == 7'b0010011 && funct3 == 3'b000);
    //assign jalr = (opcode == 7'b1100111 && funct3 == 3'b000);

    assign ext_imm_11_0 = {{20{imm_11_0[11]}}, imm_11_0};
    assign ext_imm_31_12 = {imm_31_12,{12{imm_11_0[11]}}};
    assign s_imm = {{20{imm_11_5[6]}}, imm_11_5,imm_4_0};

    MuxKey #(
        .NR_KEY(3),
        .KEY_LEN(2),
        .DATA_LEN(`XLEN)
    ) imm_select (
        .key(imm_ctl),
        .out(imm),
        .lut({
            I_TYPE, ext_imm_11_0,
            U_TYPE, ext_imm_31_12,
            S_TYPE, s_imm
        })
    );

    always@(*) begin
        case(opcode)
            default: begin
                ctl_exu = 0;
                ctl_wbu = 0;
                imm_ctl = NONE;
                ctl_lsu = 0;
            end

            7'b0110111:begin    //lui
                ctl_exu = 2'b11; //imm and zero
                ctl_wbu = 2'b10; //gpr_write_back_alu
                imm_ctl = U_TYPE;
                ctl_lsu = 0;
            end

            7'b0010011:begin
                if(funct3 == 3'b000) begin //addi
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b10; //gpr_write_back_alu
                    imm_ctl = I_TYPE;
                    ctl_lsu = 0;
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                end
            end

            7'b1100111:begin
                if(funct3 == 3'b000) begin //jalr
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b01;//branch
                    imm_ctl = I_TYPE;
                    ctl_lsu = 0;
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                end
            end

            7'b0110011: begin
                if(funct3 == 3'b000) begin //add
                    ctl_exu = 2'b10; //rs1 and rs2
                    ctl_wbu = 2'b10; //gpr_write_back_alu
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                end
            end

            7'b0000011: begin
                if(funct3 == 3'b010) begin //lw
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b11; //gpr_write_back_mem
                    imm_ctl = I_TYPE;
                    ctl_lsu = 3'b001; //lw
                end else if(funct3 == 3'b100) begin  //lbu
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b11; //gpr_write_back_mem
                    imm_ctl = I_TYPE;
                    ctl_lsu = 3'b010; //lbu
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                end
            end

            7'b0100011: begin
                if(funct3 == 3'b000) begin //sb
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b00; 
                    imm_ctl = S_TYPE;
                    ctl_lsu = 3'b011; //sb
                end else if(funct3 == 3'b010) begin  //sw
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b00;
                    imm_ctl = S_TYPE;
                    ctl_lsu = 3'b100; //sw
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                end
            end

            7'b1110011:begin
                if(funct3 == 3'b000 && imm_11_0 == 1) begin //ebreak
                    ctl_exu = 2'b00; 
                    ctl_wbu = 2'b00;
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                    ebreak();
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                    imm_ctl = NONE;
                    ctl_lsu = 0;
                end
            end
        endcase
    end

endmodule
