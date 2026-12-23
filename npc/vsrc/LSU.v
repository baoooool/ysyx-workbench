`include "defines.vh"

module LSU(
    input clk,
    input [`XLEN-1:0] address,
    input [2:0] ctl,
    input [`XLEN-1:0] rs2_val,
    output reg [`XLEN-1:0] mem_val
);

    //localparam NONE = 3'b000;
    localparam LW = 3'b001;
    localparam LBU = 3'b010;
    localparam SB = 3'b011;
    localparam SW = 3'b100;

    import "DPI-C" function int pmem_read(int raddr);
    import "DPI-C" function void pmem_write(int waddr, int wdata, byte wmask);


    //l_logic
    always@(*) begin
        case(ctl)
            default:begin
                mem_val = 0;
            end
            LW:begin
                //$display("\n[LSU] LW  ctl=%b address=%h\n", ctl, address);
                mem_val = pmem_read(address);
            end
            LBU:begin
                //$display("\n[LSU] LBU  ctl=%b address=%h\n", ctl, address);
                mem_val = ((pmem_read(address)) >> (8 * address[1:0])) & 32'h000000FF;
            end
        endcase
    end

    //s_logic
    always@(posedge clk) begin
        case(ctl)
            default:begin
            end
            SB:begin
                //$display("\n[LSU] SB  address=%h\n", address);
                pmem_write(address, rs2_val << (8 * address[1:0]), 8'b00000001 << address[1:0]);
            end
            SW:begin
                //$display("\n[LSU] SW  address=%h\n", address);
                pmem_write(address, rs2_val, 8'b00001111);
            end
        endcase
    end

endmodule
