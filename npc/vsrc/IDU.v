`include "defines.vh"

module IDU(
    input [`INST_WIDTH-1:0] inst,
    output [`GPR_ADDR_WIDTH-1:0] rs1_addr,
    output [`GPR_ADDR_WIDTH-1:0] rs2_addr,
    output [`GPR_ADDR_WIDTH-1:0] rd_addr,
    output [`XLEN-1:0] imm,
    output reg [1:0] ctl_wbu,
    output reg [1:0] ctl_exu
);

    import "DPI-C" function void ebreak();

    wire [11:0] imm_11_0;
    wire [6:0] opcode;
    wire [2:0] funct3;


    assign imm_11_0 = inst[31:20];
    assign opcode = inst[6:0];
    assign funct3 = inst[14:12];
    assign rs1_addr = inst[19:15];
    assign rs2_addr = inst[24:20];
    assign rd_addr = inst[11:7];

    //assign addi = (opcode == 7'b0010011 && funct3 == 3'b000);
    //assign jalr = (opcode == 7'b1100111 && funct3 == 3'b000);
    assign imm = {{20{imm_11_0[11]}}, imm_11_0};

    always@(*) begin
        case(opcode)
            default: begin
                ctl_exu = 0;
                ctl_wbu = 0;
            end

            7'b0010011:begin
                if(funct3 == 3'b000) begin //addi
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b10; //gpr_write back
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                end
            end

            7'b1100111:begin
                if(funct3 == 3'b000) begin //jalr
                    ctl_exu = 2'b01; //imm and rsi
                    ctl_wbu = 2'b01;//branch
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                end
            end

            7'b1110011:begin
                if(funct3 == 3'b000 && imm_11_0 == 1) begin //ebreak
                    ctl_exu = 2'b00; 
                    ctl_wbu = 2'b00;
                    ebreak();
                end else begin
                    ctl_exu = 0;
                    ctl_wbu = 0;
                end
            end
        endcase
    end

endmodule
