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

.section .bss
.balign 4
.global op1f_radio_service_room
.type op1f_radio_service_room, STT_OBJECT
op1f_radio_service_room:
    .space 16
.size op1f_radio_service_room, .-op1f_radio_service_room
