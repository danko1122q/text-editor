#ifndef UNDO_H
#define UNDO_H

void editorSnapshotPush(int startRow, int oldCount);
void editorSnapshotFinish(void);

void editorUndo(void);
void editorRedo(void);

#endif
