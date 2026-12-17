/* SCREEN_PICKER_EXIT's update: the picker scene keeps running while the
 * screen fades out (a plain tail call to PickerScene_Update). */
extern void PickerScene_Update(void);

void PickerExit_Update(void) {
    PickerScene_Update();
}
