#ifndef EDITOROPS_H
#define EDITOROPS_H

void editorInsertChar(int c);
void editorInsertBytes(const char *buf, int len);
void editorInsertTab(void);
void editorInsertNewline(void);
void editorDelChar(void);

#endif
