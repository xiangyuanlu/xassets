//
//  IOTSafeSDK.h
//  SafeUtils
//
//  Created by wlx on 2019/4/4.
//  Copyright © 2019年 com.ccb.name. All rights reserved.
//

#ifndef IOTSafeSDK_h
#define IOTSafeSDK_h

//1-错误码说明+
//////////////////////////////////////////////////////////
#define  ERROR_IOS_PARA                 -1100  //ios中间层入参数转换失败              +
#define  ERROR_ANDROID_PARA_NULL        -1101  //android中间层入参para NULL         +
#define  ERROR_ANDROID_PARA_APPID       -1102  //android中间层入参转换APPID错误       +
#define  ERROR_ANDROID_PARA_DevID       -1103  //android中间层入参转换DevID错误       +
#define  ERROR_ANDROID_PARA_PLAIN       -1104  //android中间层入参转换PlainData错误   +
#define  ERROR_ANDROID_PARA_CHIPHER     -1105  //android中间层入参转换cipherData错误  +
#define  ERROR_ANDROID_PARA_PLAINCMD    -1106  //android中间层入参转换plainCmmd错误   +
#define  ERROR_ANDROID_PARA_CHIPCMD     -1107  //android中间层入参转换cipherCmmd错误  +
#define  ERROR_ANDROID_PARA_SIGNAUTH    -1108  //android中间层入参转换signAuth错误    +
#define  ERROR_ANDROID_PARA_EPC         -1109  //android中间层入参转换epc错误         +
#define  ERROR_ANDROID_PARA_USER        -1110  //android中间层入参转换user错误        +


#define  ERROR_SDK_NO_INIT              -1000   //SDK未初始化+
#define  ERROR_SDK_FILEDIR              -1001   //文件路径检查失败+

#define  ERROR_PARA                     -2001   //入参参数错误+
#define  ERROR_DEVICE_NOTADD            -2002   //设备添加失败+
#define  ERROR_DEVICE_ACTIVE            0       //错误码整理后将-2003改为0   //设备已激活-该值需固定jni层用+
#define  ERROR_DEVICE_NOTACTIVE         -2004   //设备未激活+

#define  ERROR_DEVICE_NOTACTIVEPRE      -2005   //设备未先预激活请求+
#define  ERROR_DEVICE_NOTACTIVELOADKEY  -2006   //设备未先预激活加载密钥请求+

#define  ERROR_ACT_GET_VEND_KEY  -2007   //激活从内存获取VendorKey错误+
#define  ERROR_PRE_GET_VEND_KEY  -2008   //预签到获取厂商密钥失败+
#define  ERROR_DPO_GET_DATA_KEY  -2009   //数据保护获取DATA_KEY失败+
#define  ERROR_DPA_GET_DATA_KEY  -2010   //数据解析获取DATA_KEY失败+
#define  ERROR_CPO_GET_CMMD_KEY  -2011   //指令保护获取COMMAND_KEY失败+
#define  ERROR_CPA_GET_CMMD_KEY  -2012   //指令解析获取COMMAND_KEY失败+
#define  ERROR_FPO_GET_DATA_KEY  -2013   //文件保护获取DATA_KEY失败+
#define  ERROR_FPA_GET_DATA_KEY  -2014   //文件解析获取DATA_KEY失败+

#define  ERROR_ACT_TYPE_FAIL_BEG  -3100   //组激活请求指令报错            -3100到-3199+
#define  ERROR_PRS_TYPE_FAIL_BEG  -3200   //组预签到指令其他失败情况分类    -3200到-3299+
#define  ERROR_SIG_TYPE_FAIL_BEG  -3300   //处理签到其他失败情况分类       -3300到-3399+
#define  ERROR_DPO_TYPE_FAIL_BEG  -3400   //处理数据保护其他失败情况分类    -3400到-3499+
#define  ERROR_DPA_TYPE_FAIL_BEG  -3500   //处理数据解析其他失败情况分类    -3500到-3599+
#define  ERROR_CPO_TYPE_FAIL_BEG  -3600   //处理指令保护其他失败情况分类    -3600到-3699+
#define  ERROR_CPA_TYPE_FAIL_BEG  -3700   //处理指令解析其他失败情况分类    -3700到-3799+
#define  ERROR_FPO_TYPE_FAIL_BEG  -3800   //处理文件数据保护其他失败情况分类 -3800到-3899+
#define  ERROR_FPA_TYPE_FAIL_BEG  -3900   //处理文件数据解析其他失败情况分类 -3900到-3999+

#define  ERROR_GETR1                    -3001   //预签到生成R1失败+
#define  ERROR_CHKR1LEN                 -3002   //预签到生成的R1长度检查失败+
#define  ERROR_RESULT_LEN               -3003   //结果长度为0+
#define  ERROR_DEVICE_NOTSIGNIN         -3005   //设备未签到+
#define  ERROR_SING_CHECK_SRV           -3006   //签到认证服务端失败(R1'与R1不一致)+


#define  ERROR_INTERNAL_PRE             -4000   //8000内部错误开头==>发送激活请求前处理失败       -4000到-4099+
#define  ERROR_HTTP_PRE                 -4100   //9000通讯错误开头==>激活请求http/https通讯错误  -4100到-4199+
#define  ERROR_HTTP_GATE_PRE            -4200   //9200解析网关报错开头==>解析激活请求网关报错开头  -4200到-4299+
#define  ERROR_HTTP_KEYS_PRE            -4300   //9300解析key报错开头==>解析key报错开头(key列表) -4300到-4399+
#define  ERROR_HTTP_PACK_NOTICE_PRE     -4400   //组激活校验指令通讯报文报错                     -4400到-4499+
#define  ERROR_INTERNAL_SAVE            -4500   //9100存密钥错误开头==>存密钥失败情况分类         -4500到-4599"+

#define  ERROR_SRV_PRE                  -7000  //7000后台服务报错+
#define  ERROR_SRV_PRE_ACT_REQ          -7000  //激活请求后台服务报错-7000+
#define  ERROR_SRV_PRE_ACT_NOT          -7001  //激活验证后台服务报错-7001+



enum STATUS{Init=0,PreActive,LoadKeying,Active,Signin}; //0,1,2,3,4
//2-返回结构对象说明+
//////////////////////////////////////////////////////////
typedef struct EAResponse_st{ //设备激活+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
}EAResponse;

typedef struct PSIResponse_st{//预签到+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
	char signinParam[236+1];//[512*2+1];//签到参数+
}PSIResponse;

typedef struct SIResponse_st{//签到+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
	char signinToken[84+1];//[512*2+1];//签到凭证+
}SIResponse;

typedef struct SDPResponse_st{//数据保护+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
    long  dataLen;            //数据长度+
    
    char *data;               //数据  用完需要外部使用SDKFreeData(char *ptr)释放内存+
}SDPResponse;

typedef struct SCPResponse_st{//指令+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
    long dataLen;             //数据长度+
    
    char *data;               //数据  用完需要外部使用SDKFreeData(char *ptr)释放内存+
}SCPResponse;

typedef struct EFResponse_st{//设备指纹+
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
    char finger[64+1];        //设备指纹+
}EFResponse;

typedef struct SOResponse_st{//退出签到+
    int result;              //0成功，非0失败+
    
    char msg[256+1];         //操作失败的具体原因+
}SOResponse;


typedef struct FDPResponse_st{
    int result;               //0成功，非0失败+
    
    char msg[256+1];          //操作失败的具体原因+
    
    long  dataLen;            //数据长度+
    
    char *data;               //数据  用完需要外部使用SDKFreeData(char *ptr)释放内存+
}FDPResponse;


//4-接口说明+
//////////////////////////////////////////////////////////

//函数定义 获取版本号
//参数说明:
//version 版本号
//返回结果对象说明: 无+
#ifdef WIN32
void GetVersionWin(char version[256]);
#else
void GetVersion(char version[256]);
#endif
void GetSdkVersion(char version[256]);


//函数定义 7.0.0-SDK初始化
//参数说明:
//strategies，由多个策略组成，每个策略按按json格式组织
//该参数为扩展用.
//返回结果说明:  0成功，非0失败
int InitSDK(char *strategies);



//函数定义 7.1-EquipmentActivation：设备激活
//参数说明:
//eaResponse,外部传入结果指针
//devId,设备ID
//appId,应用ID
//EAResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result        0成功，非0失败（特别说明：设备已激活会返回-2003，其应宏定义ERROR_DEVICE_ACTIVE，建议应用层视情况特殊处理也转义为成功。即0和-2003都当做成功处理）
//msg           操作失败的具体原因+
EAResponse * EquipmentActivation( EAResponse *response,char * devId, char * appId);

//函数定义 7.2-PreSignIn：预签到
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
PSIResponse * PreSignIn( PSIResponse *response,char * devId, char *  appId);


//函数定义 7.3-SignIn：签到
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
SIResponse * SignIn( SIResponse *response,char *  devId, char *  appId,char *  sdata);



//函数定义 7.4-SignOut：退出签到
//参数说明:
//soResponse,外部传入结果指针
//devId,设备ID
//appId,应用ID
//SOResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result        0成功，非0失败
//msg           操作失败的具体原因+
SOResponse * SignOut( SOResponse *response,char * devId, char * appId);


//函数定义 7.5-EquipmentFinger：设备指纹
//参数说明:
//efResponse,外部传入结果指针
//devId,设备ID
//appId,应用ID
//EFResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result        0成功，非0失败
//msg           操作失败的具体原因
//finger        设备指纹+
EFResponse * EquipmentFinger( EFResponse *response,char * devId, char * appId);



//函数定义 释放内存
//参数说明
//ptr            需要释放的指针（数据保护和解析，指令保护和解析，文件数据保护和解析等中指明需释放response.data）
//               ********注意！！！！！！！！不要直接使用free函数代替
//返回结果说明+
void SDKFreeData(char *data);


//函数定义  7.6.1-SecDataProtect：数据保护
//参数说明:
//sdpResponse,外部传入结果指针
//appId,应用ID
//plainData,明文数据
//plainDataLen,明文数据内容长度
//SDPResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result;     //0成功，非0失败
//msg[256+1]; //操作失败的具体原因
//dataLen;    //结果数据长度
//data;       //结果数据  用完需要外部使用SDKFreeData(response.data)释放内存  ********注意！！！！！！！！不要直接使用free函数代替+
SDPResponse * SecDataProtect( SDPResponse *response,char *  devId, char *  appId,char *  plainData,int plainDataLen);

//函数定义  7.6.2-SecDataParse：数据解析
//参数说明:
//sdpResponse,外部传入结果指针
//appId,应用ID
//cipherData, 密文数据
//cipherDataLen,密文数据内容长度
//SDPResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result;     //0成功，非0失败
//msg[256+1]; //操作失败的具体原因
//dataLen;    //结果数据长度
//data;       //结果数据  用完需要外部使用SDKFreeData(response.data)释放内存  ********注意！！！！！！！！不要直接使用free函数代替+
SDPResponse * SecDataParse( SDPResponse *response,char *  devId, char *  appId,char *  cipherData,int cipherDataLen);




//函数定义 7.7.1-SecCommandProtect：指令保护
//参数说明:
//scpResponse,外部传入结果指针
//devId,设备ID
//appId,应用ID
//plainCmmd,明文指令
//plainCmmdLen,明文数据内容长度
//SCPResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result;     //0成功，非0失败
//msg[256+1]; //操作失败的具体原因
//dataLen;    //结果数据长度
//data;       //结果数据  用完需要外部使用SDKFreeData(response.data)释放内存  ********注意！！！！！！！！不要直接使用free函数代替+
SCPResponse * SecCommandProtect( SCPResponse *response,char * devId, char * appId,char * plainCmmd,int plainCmmdLen);



//函数定义 7.7.2-SecCommandParse：指令解析
//参数说明:
//scpResponse,外部传入结果指针
//devId,设备ID
//appId,应用ID
//cipherCmmd,密文指令
//cipherCmmdLen,密文指令内容长度
//SCPResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result;     //0成功，非0失败
//msg[256+1]; //操作失败的具体原因
//dataLen;    //结果数据长度
//data;       //结果数据  用完需要外部使用SDKFreeData(response.data)释放内存  ********注意！！！！！！！！不要直接使用free函数代替+
SCPResponse * SecCommandParse( SCPResponse *response,char * devId, char * appId,char * cipherCmmd,int cipherCmmdLen);



//函数定义  7.8.1-FileDataProtect：文件数据保护
//参数说明:
//FDPResponse,外部传入结果指针
//appId,应用ID
//plainData,明文数据
//plainDataLen,明文数据内容长度
//FDPResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result;     //0成功，非0失败
//msg[256+1]; //操作失败的具体原因
//dataLen;    //结果数据长度
//data;       //结果数据  用完需要外部使用SDKFreeData(response.data)释放内存  ********注意！！！！！！！！不要直接使用free函数代替+
FDPResponse * FileDataProtect(FDPResponse *response,char *  devId, char *  appId,char *  plainData,int plainDataLen);


//函数定义  7.8.2-FileDataParse：文件数据解析
//参数说明:
//fdResponse,外部传入结果指针
//appId,应用ID
//cipherData, 密文数据
//cipherDataLen,密文数据内容长度
//FDPResponse，返回结果对象
//返回外部传入结果对象说明:
//属性    类型    说明
//result;         //0成功，非0失败
//msg[256+1];     //操作失败的具体原因
//dataLen;        //结果数据长度
//data;           //结果数据  用完需要外部使用SDKFreeData(response.data)释放内存  ********注意！不要直接使用free函数代替+
FDPResponse * FileDataParse( FDPResponse *response,char *  devId, char *  appId,char *  cipherData,int cipherDataLen);





#endif /* IOTSafeSDK_h */
