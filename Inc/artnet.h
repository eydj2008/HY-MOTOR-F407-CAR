#ifndef __ARTNET_H__
#define __ARTNET_H__

//2017-5-5  dj.y

#define        strArtNet      "Art-Net"

#define     ProtocolVersion             0x0e     //14
#define     UDP_PORT_ARTNET             0x1936   //dec=6454

//OpCode    Transmitted low byte first
#define     OpollVal                    0x2000    //广播
#define     OpollReplyVal               0x2100
#define     OpDiagDataVal               0x2300    //诊断信息
#define     OpCommandVal                0x2400
#define     OpOutDmxVal                 0x5000    //artnet/dmx512
#define     OpNxsVal                    0x5100    //except RDM
#define     OpSyncVal                   0x5200
#define     OpAddressVal                0x6000
#define     OpInputVal                  0x7000
#define     OpTodRequestVal             0x8000
#define     OpTodDataVal                0x8100

#define     OpTodControlVal             0x8200
#define     OpRDMVal                    0x8300     
#define     OpRDMSubVal                 0x8400
#define     OpVideoSetupVal             0xA010

#define     OpVideoPaletteVal           0xA020
#define     OpVideoDataVal              0xA040
#define     OpMacMasterVal              0xf000
#define     OpMacSlaveVal               0xf100
#define     OpFirmwareMasterVal         0xf200
#define     OpFirmwareReplyVal          0xf300

#define     OpFileTnMasterVal           0xf400
#define     OpFileFnMasterVal           0xf500
#define     OpFileFnReplyVal            0xf600
#define     OplpProgVal                 0xf800
#define     OplpProgReplyVal            0xf900

#define     OpMediaVal                  0x9000
#define     OpMediaPatchVal             0x9100
#define     OpMediaControlVal           0x9200
#define     OpMediaControlReplyVal      0x9300
#define     OpTimeCodeVal               0x9700
#define     OpTimeSyncVal               0x9800
#define     OpTriggerVal                0x9900
#define     OpDirectoryVal              0x9a00
#define     OpDirectoryReplyVal         0x9b00

#define     OpAutoPromVal               0xA000       //自动节目播放

/*
-----------------------------------------------------------
MADRIX
-------------------------------------
80 TCP
255.255.255.255   31772  广播 UDP 口  
"192.168.0.255"   18753  升级 UDP 口  MADRIX
6455  UDP 未知
3455  UDP 未知
6454  UDP Art-Net
-----------------------------------------------------------
*/

//Type_ArtPoll
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  TalkToMe;   //
     u8  Priority;   //
     
     
     
} Type_ArtPoll; //Type_ArtNet;

extern Type_ArtPoll ArtNet;

//extern Type_ArtNet ArtNet;

//Type_ArtPollReply
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;     //Transmitted low byte first
     u8  IPaddress[4];   //Node addr
     u16 Port;   //0x1936  = 6454
     u8  VersinfoH;  //revision num
     u8  VersinfoL;  //revision num 14 low
     u8  NetSwitch;  
     u8  SubSwitch;
     u8  OemHi;      //OEM
     u8  OemLo;
     u8  UbeaVersion; //固件版本
     u8  Status1;
     u8  EstaManLo;  //The ESTA manufacturer code
     u8  EstaManHi; 
     u8  ShortName[18];  //The Controller uses the ArtAddress packet to program this string. Max length is 17 characters plus the null.
     u8  LongName[64];   //Max length is 63 characters 
     u8  NodeReport[64];
     u8  NumPortsHi;
     u8  NumPortsLo;
     //4 channel in or out
     u8  PortTypes[4];   //A product with 4 inputs and 4 outputs would report 0xc0, 0xc0, 0xc0, 0xc0
     u8  GoodInput[4];
     u8  GoodOutput[4];
     u8  SwIn[4];
     u8  SwOut[4];
     u8  SwVideo;
     u8  SwMacro;
     u8  SwRemote;
     u8  Spare[3];   //Not used, set to zero
     u8  Style;
     u8  MAC[6];    //0 Hi    5 Lo
     u8  BindIp[4];
     u8  BindIndex;
     u8  Status2;
     u8  Filler[26];  //Transmit as zero. For future expansion
     
     
} Type_ArtPollReply;

//Command
#define   CmdProgramPort        0
#define   CmdProgramSubMask     1
#define   CmdProgramIPaddr      2
#define   CmdEnableDHCP         6
#define   CmdEnableProgram      7



typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Filler1;    //
     u8  Filler2;   //
     u8  Command;
     u8  Filler4;
     u8  ProgIp[4];   //0 Hi  192.168.0.x
     u8  ProgSm[4];  //255.0.0.0 
     u8  ProgPort[2];  //0 Hi
     u8  Spare[8];    //NC
     
     
} Type_ArtIpProg;


typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Filler1;    //
     u8  Filler2;    //
     u8  Filler3;
     u8  Filler4;
     u8  ProgIp[4];   //0 Hi  192.168.0.x
     u8  ProgSm[4];   //0 Hi  255.0.0.0 
     u8  ProgPort[2]; //0 Hi
     u8  Status;      //BIT6 CHCP ENABLED
     u8  Spare[7];    //NC
     
     
} Type_ArtIpProgReply;

// Type_ArtAddress
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  VersinfoH;  //revision num
     u8  VersinfoL;  //revision num 14 low
     u8  NetSwitch; 
     u8  BindIndex;

     u8  ShortName[18];  //The Controller uses the ArtAddress packet to program this string. Max length is 17 characters plus the null.
     u8  LongName[64];   //Max length is 63 characters 
     u8  SwIn[4];
     u8  SwOut[4];
     u8  SubSwitch;
     u8  SwVideo;
     u8  Command;   
     
} Type_ArtAddress;


/*
-----------------------------------------------------------------
Table 5 – Priority Codes:
The following table details the Diagnostics Priority codes. These are used in ArtPoll and
ArtDiagData.
Code Mnemonic Description
0x10 DpLow Low priority message.
0x40 DpMed Medium priority message.
0x80 DpHigh High priority message.
0xe0 DpCritical Critical priority message.
0xf0 DpVolatile Volatile message. Messages of this type are displayed
on a single line in the DMX-Workshop diagnostics
display. All other types are displayed in a list box.
------------------------------------------------------------------
*/
// Type_ArtDiagData
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Filler1;    //0 Ignore by receiver, set to zero by sender
     u8  Priority;   //see up Table 5
     u8  Filler2;
     u8  Filler3;
     u8  LengthHi;
     u8  LengthLo;
     u8  Data[512];   // ASCII text array, null terminated. Max length is
                      // 512 bytes including the null terminator. 
     
} Type_ArtDiagData;


// Type_ArtTimeCode
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Filler1;    //0 Ignore by receiver, set to zero by sender
     u8  Filler2;
     u8  Frames;
     u8  Seconds;
     u8  Minutes;
     u8  Hours;   
     u8 Type;       //0 fiim 24ps /1 ebu 25 /2 DF 29.97 /3 SMPTE 30fps                
     
} Type_ArtTimeCode;


// Type_ArtCommand
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  EstaManHi;
     u8  EstaManLo;
     u8  LengthHi;
     u8  LengthLo;
     u8  Data[512];  //ascii
     
     
} Type_ArtCommand;


// Type_ArtTrigger
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Filler1;
     u8  Filler2;
     u8  OemCodeHi;
     u8  OemCodeLo;
     u8  Key;
     u8  SubKey;
     u8  Data[512];  //The interpretation of the payload is defined by the Key.
     
     
} Type_ArtTrigger;


// Type_ArtDmx
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Sequence;   //The sequence number 包号
     u8  Physical;  //The physical input port from which DMX512
     u8  SubUni;    //space low  域空间 地址
     u8  Net;       //space high 
     u8  LengthHi;
     u8  LengthLo;
     u8  Data[512];  //A variable length array of DMX512 lighting data.
     
     
} Type_ArtDmx;


// Type_ArtSync
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Aux1;   //0  
     u8  Aux2; 
} Type_ArtSync;

// Type_ArtFirmwareMaster-------------------------------------------------------------------
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Filler1;    //AA
     u8  Filler2;    //55     
     u8  Type;       //A5    //擦出指令 
     u8  Bolckld;
     u8  FirmwareLength[4];  //0 Hi
     u8  Spare[20];    // 0 1 PacketNo
     u8  Data[1024];   //Firmware File Format: 75
     u16 crc16;        //low first   YONYON ADD IN
     
} Type_ArtFirmwareMaster;

/*
Type   flash
0x50 start
0xA0 JUMP TO BOOT
0xA5 Erased
0x55 write
0xAA END
*/
typedef enum e_FirmType
{
      LastSuccess = 0x00,    
      OK          = 0x01,
      JumpToApp   = 0xA0,
	 JumpToBoot  = 0xA1,
	 Erased      = 0xA5,
	 Write       = 0x55,
	 Start       = 0x50,
	 End         = 0xAA,
      NG          = 0xFF,
} Type_ArtFirmType;

// Type_ArtFirmwareReply--------------------------------------------------------------------
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Filler1;
     u8  Filler2;
     u8  Type;       //0x00 Last packet received successfully /0x01 ok  /0xff ng
     u8  Spare[21];
     u16 crc16;

     
} Type_ArtFirmwareReply;



//typedef struct {
//    u8 ID[8];         //"Art-Net"
//    u16 OpCode;      // See Doc. Table 1 - OpCodes eg. 0x5000 OpOutput / OpDmx
//    u16 version;     // 0x0e00 (aka 14)
//    u8  seq;         // monotonic counter
//    u8  physical;    // 0x00
//    u8  subUni;      // low universe (0-255)
//    u8  net;         // high universe (not used)
//    u16 length;      // data length (2 - 512)
//    u8 data[512];  // universe data
//} Type_ArtnetDmx;

/*
// Type_ArtDmx
typedef struct
{
     u8  ID[8];  //Art-Net 0x00
     u16 OpCode;
     u8  ProtVerHi;  //revision num
     u8  ProtVerLo;  //revision num 14 low
     u8  Sequence;   //The sequence number 包号
     u8  Physical;  //The physical input port from which DMX512
     u8  SubUni;
     u8  Net;
     u8  LengthHi;
     u8  LengthLo;
     u8  Data[512];  //A variable length array of DMX512 lighting data.
     
     
} Type_ArtDmx;
*/

// Type_AutoProm    //自动播放节目  非标准ARTNET
typedef struct
{
	u8  ID[8];       //Art-Net 0x00
	u16 OpCode;      //
	u8  ProtVerHi;   //revision num
	u8  ProtVerLo;   //revision num 14 low
	u8  Physical;    // 0x00  播放至哪个端口
	u8  SubUni;      // low universe (0-255)  子域     
	u8  PromNo;      //节目号
	u8  PlayTimes;   //播放次数
	u16 CRC16;       // 预留 CRC16     
	u16 Sequence;   //The sequence number 包号   20ms*50=1s*60 = 3000 包/分   节目下面的数据包    
	u16 PacketLeng;   //该节目有多少包, 数据长度.
	u16 Length;     //数据长度
	u8  Data[512];  //A variable length array of DMX512 lighting data.     

} Type_AutoProm;



//typedef (void *ArtFunc(void))       TypeFunc;

typedef struct ArtPoll
{
     u16 RecvFlag:1;
     u16 RecvJmpFlag:1;
     u16 UDPFlag:1;
     
     
     u16 size;
     void (*SendData)();
     void (*Processing)();
     
     
} TypeArtFunc;


typedef struct tUDP
{
     u32 IPaddr;
     u16 Port;
     
     
} TypeUDP;

//------------------------------------------------------------------------------------------
extern Type_ArtDmx  ArtDmx;
extern Type_ArtDmx  *pArtDmx;




#endif
