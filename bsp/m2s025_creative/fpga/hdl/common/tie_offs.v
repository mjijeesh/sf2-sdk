module tie_offs (
    output wire led2_green,
    output wire led2_red,
    output wire spi_0_holdn
);
    assign led2_green  = 1'b0;
    assign led2_red    = 1'b0;
    assign spi_0_holdn = 1'b1;
endmodule