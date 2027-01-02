/* radio settings: the radio's service, entered by the jump the loader writes at 0x8c0e2048. Calls ours, then lets the
 * firmware's function run through the room (the displaced instructions and the jump back). It takes no arguments. */
.text
.align 2
.global op1f_radio_service
.type op1f_radio_service, STT_FUNC
op1f_radio_service:
    [--SP] = RETS;
    SP += -12;
    CALL op1f_radio_tx_service;
    SP += 12;
    RETS = [SP++];
    P1.H = op1f_radio_service_room;
    P1.L = op1f_radio_service_room;
    JUMP (P1);
.size op1f_radio_service, .-op1f_radio_service

/* SHOW RDS: the firmware's radiotext, a group of it taken (0x8c0e16ee, the load of its buffer's address). R6 and R7 hold
 * blocks C and D, P1 the piece's number, R4 the kind of group (0x2a or 0x2b), and the byte at SP + 0x53 is block B's low
 * one. P1 is kept and P5 loaded as it was; the other scratch registers are loaded again before they are read. */
.global op1f_rds_group
.type op1f_rds_group, STT_FUNC
op1f_rds_group:
    R2 = B[SP + 0x53] (Z);
    [--SP] = RETS;
    [--SP] = P1;
    SP += -12;
    R0 = R4 << 8;
    R2 = R2 | R0;
    R0 = R6.L (Z);
    R1 = R7.L (Z);
    CALL op1f_rds_text_group;
    SP += 12;
    P1 = [SP++];
    RETS = [SP++];
    P5.H = 0x8401;
    P5.L = 0xb128;
    RTS;
.size op1f_rds_group, .-op1f_rds_group

/* The firmware's RDS reset, at each tune and seek (0x8c0e1016, the same load into R0): counted. R1 and R2 are the
 * firmware's. */
.global op1f_rds_reset
.type op1f_rds_reset, STT_FUNC
op1f_rds_reset:
    P1.H = op1f_rds_tuned;
    P1.L = op1f_rds_tuned;
    R0 = [P1];
    R0 += 1;
    [P1] = R0;
    R0.H = 0x8401;
    R0.L = 0xb128;
    RTS;
.size op1f_rds_reset, .-op1f_rds_reset

.section .bss
.balign 4
.global op1f_radio_service_room
.type op1f_radio_service_room, STT_OBJECT
op1f_radio_service_room:
    .space 16
.size op1f_radio_service_room, .-op1f_radio_service_room
