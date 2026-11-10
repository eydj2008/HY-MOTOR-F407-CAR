#include "motor.h"        //电机公共定义
#include "motorf.h"

/*====================================================================================================
    PID Function

    The PID (比例、积分、微分) function is used in mainly
    control applications. PIDCalc performs one iteration of the PID
    algorithm.

    While the PID function works, main is just a dummy program showing
    a typical usage.
=====================================================================================================*/
//位置式
typedef struct tPID
{
    DataTypeMf  SetPoint;           //  设定目标 Desired Value

    DataTypeMf  Proportion;         //  比例常数 Proportional Const
    DataTypeMf  Integral;           //  积分常数 Integral Const
    DataTypeMf  Derivative;         //  微分常数 Derivative Const

    DataTypeMf  LastError;          //  Error[-1]
    DataTypeMf  PrevError;          //  Error[-2]
    DataTypeMf  SumError;           //  Sums of Errors

} type_PID;

//增量式
typedef struct tIncPID
{
    DataTypeMf SetPoint; //设定目标 Desired Value
    DataTypeMf SumError; //误差累计
    DataTypeMf LastError; //Error[-1]
    DataTypeMf PrevError; //Error[-2]
    DataTypeMf MaxOut;    //最大调整量
    DataTypeMf MinOut;    //最小调整量

    DataTypeMf Proportion; //比例常数 Proportional Const
    DataTypeMf Integral; //积分常数 Integral Const
    DataTypeMf Derivative; //微分常数 Derivative Const

} type_incPID;


u16 EQfloatFunc(DataTypeMf fA, DataTypeMf fB);

DataTypeMf  CalcVelocityFunc(DataTypeMf t1, DataTypeMf c, DataTypeMf v0);
DataTypeMf  CalcPosFunc(DataTypeMf t1, DataTypeMf c, DataTypeMf v0);
DataTypeMf  CalcPos3Func(DataTypeMf t1, DataTypeMf c, DataTypeMf v0);
//DataTypeMf IterationFindTimeFunc(DataTypeMf c, DataTypeMf v0, DataTypeMf pos);
DataTypeMf VFindTimeFunc(DataTypeMf c, DataTypeMf v0, DataTypeMf v1);
DataTypeMf PosFindTimeFunc(DataTypeMf c, DataTypeMf v0, DataTypeMf pos);

DataTypeMf StatisticPosFindTimeFunc(DataTypeMf c, DataTypeMf v0, DataTypeMf pos );

//================================================================================
//DataTypeMf PidCalcFunc(s32 next, DataTypeMf max);
//int IncPIDCalc(type_incPID *pPtr, int NextPoint);
//DataTypeMf IncPIDCalc(type_incPID *pPtr, DataTypeMf NextPoint);

void PidCalcFunc(DataTypeMf *pOut, Pid_type *pp, DataTypeMf input);

DataTypeMf TakeNumFloatFunc(DataTypeMf x, DataTypeMf precision);
//-----------------------------------------------------------------------------------

s32 VRpmTosinadd(DataTypeMf v);
DataTypeMf VsinaddToRpm(s32 sinadd);
s32 VRpsTosinadd(DataTypeMf v);
//-----------------------------------------------------------------------------------
s32 PosRadToMicrostep(DataTypeMf round);
DataTypeMf PosMicrostepToRad(s32 posstep);
s32 VRadsTosinadd(DataTypeMf v);
DataTypeMf VsinaddToRads(s32 sinadd);

//=================================================================================
s32 PosRoundToMicrostep(DataTypeMf round);
DataTypeMf PosMicrostepToRound(s32 posstep);
//=================================================================================
DataTypeMf  JerkCalcVmaxFunc(MotorIt_type It);
DataTypeMf  JerkCalcV1Func(MotorIt_type It);
DataTypeMf  JerkCalcV3Func(MotorIt_type It);

DataTypeMf  JerkCalcPos1Func(MotorIt_type It);     //pos1
DataTypeMf  JerkCalcPosFunc(MotorIt_type It);      //pos = pos1+pos2+pos3
DataTypeMf  JerkCalcPos3Func(MotorIt_type It);
DataTypeMf  JerkCalcPos567Func(u16 num, DataTypeMf v3);

DataTypeMf  JerkV3FindRootT1Func(MotorIt_type It);
DataTypeMf  JerkPosFindTimeFunc(MotorIt_type It);

DataTypeMf SecantFindRootFunc(DataTypeMf x0,DataTypeMf x, int k);

//=================================================================================



