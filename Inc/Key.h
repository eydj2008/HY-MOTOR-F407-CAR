
#ifndef  __KEY_H_
#define  __KEY_H_

void ReadKeyFunc(void);

KEY_CODE_Type ScanKeyFunc(u16 KeyNum);

void Key1CodeFunc(KEY_CODE_Type keycode);
void Key2CodeFunc(KEY_CODE_Type keycode);
void Key3CodeFunc(KEY_CODE_Type keycode);
void Key4CodeFunc(KEY_CODE_Type keycode);


void Key1DownFunc(void);
void Key2DownFunc(void);
void Key3DownFunc(void);
void Key4DownFunc(void);


void Key1ReleaseFunc(void);
void Key2ReleaseFunc(void);
void Key3ReleaseFunc(void);
void Key4ReleaseFunc(void);

void Key1NOkeyFunc(void);
void Key2NOkeyFunc(void);
void Key3NOkeyFunc(void);
void Key4NOkeyFunc(void);


void Key1LongFunc(void);
void Key2LongFunc(void);
void Key3LongFunc(void);
void Key4LongFunc(void);

void Key1Long1sFunc(void);
void Key2Long1sFunc(void);
void Key3Long1sFunc(void);
void Key4Long1sFunc(void);



#endif


