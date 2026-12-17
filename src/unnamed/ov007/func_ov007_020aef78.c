/* PickerExit_Update @ 0x20aef78 (ov007) -- tail-call veneer to PickerScene_Update (0x20b9640).
 * ldr ip, [pc]; bx ip; .word 0x20b9640
 */
extern void PickerScene_Update(void);

void PickerExit_Update(void) {
    PickerScene_Update();
}
