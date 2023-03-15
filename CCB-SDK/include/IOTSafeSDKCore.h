//
//  IOTSafeSDKV2.h
//  SafeUtils
//
//  Created by wlx on 2019/4/4.
//  Copyright © 2019年 com.ccb.name. All rights reserved.
//

#ifndef IOTSafeSDKV2_h
#define IOTSafeSDKV2_h

#include "IOTSafeSDK.h"


typedef struct StaResponse_st{ //设备激活+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
    int status;               //0x0，未激活状态；    0x1，未签到状态；    0x2，签到状态+
}StaResponse;

typedef struct HbSerResponse_st{//心跳+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
    char heartcmd[512+1];    //结果+
}HBSERResponse;

typedef struct HbCfmResponse_st{//心跳
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
    char confirmcmd[512+1];    //结果+
}HBCFMResponse;


//PEAResponse * ActivationReqCore ( PEAResponse *response,char * devId, char * appId);
//EquipmentActivationTrade
//EAResponseLoadKeys * ActivationLoadKeysCore( EAResponseLoadKeys *response,char * devId, char * appId,char *Ret_Enc_Inf);
//EquipmentActivationCheckTrade
//EAResponseConfirm * ActivationConfirmCore( EAResponseConfirm *response,char * devId, char * appId,char *Res_Rtn_Code);

//函数定义 7.2-PreSignInCore：预签到
//参数说明:
//psiResponse,外部传入结果指针
//devId,设备ID
//appId,应用ID
//PSIResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result        0成功，非0失败
//msg           操作失败的具体原因
//signinParam   签到参数+
PSIResponse * PreSignInCore ( PSIResponse *response,char * devId, char *  appId);

//函数定义 7.3-SignInCore：签到
//参数说明:
//siResponse,外部传入结果指针
//appId,应用ID
//sdata,预签到返回的认证数据字符窜
//SIResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result        0成功，非0失败
//msg           操作失败的具体原因
//signinToken   签到凭证+
SIResponse * SignInCore ( SIResponse *response,char *  devId, char *  appId,char *  sdata);

StaResponse * StatusCheck( StaResponse *response,char * devId, char * appId);

HBSERResponse * HeartbeatReqCore( HBSERResponse *response,char * devId, char * appId);

HBCFMResponse * HeartbeatCfrmCore( HBCFMResponse *response,char * devId, char * appId,char * cmmd,int cmmdLen);


int DoHeartbeat(char *devId,char *appId,int count);

void HeartbeatHandler(int sig);
#endif /* IOTSafeSDK_h */
