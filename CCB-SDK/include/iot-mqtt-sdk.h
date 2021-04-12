#ifndef IOT_MQTT_SDK_H
#define IOT_MQTT_SDK_H

#include "xdefines.h"

#ifdef __cplusplus
extern "C"
{
#endif

#if defined(WIN32) || defined(_WIN32) || defined(WIN64) || defined(_WIN64)
#define LIBIOTMQTT_EXPORT __declspec(dllexport)
#else
#define LIBIOTMQTT_EXPORT
#endif

    enum iot_err_t
    {
        IOT_ERR_SUCCESS = 0,
        IOT_ERR_FAILED = 1
    };

    typedef struct IoTDeviceLogin
    {
        char uniqueId[64];
        char appId[64];
    } IoTDeviceLogin;

    typedef struct AsyncEvent
    {
        char EventId[64];
        char EventName[32];
        int32_t EventTime;
        char EventData[2048];
        char UserAppId[64];
    } AsyncEvent;

    typedef void (*CallBack)(AsyncEvent asyncEventData);

    /* user should handle signals */
    LIBIOTMQTT_EXPORT void SetCfgPath(const char *path);
    LIBIOTMQTT_EXPORT const char *CurrentVersion(void);
    LIBIOTMQTT_EXPORT int32_t GetErrorCode(void);
    /* generate device id by unique id and app id, need to release the returned pointer */
    LIBIOTMQTT_EXPORT const char *GenerateDeviceId(const char *uniqueId, const char *appId);
    /* generate event id by device id, need to release the returned pointer */
    LIBIOTMQTT_EXPORT const char *GenerateEventId(const char *deviceId);
    /* P8 application auto register */
    LIBIOTMQTT_EXPORT bool AutoRegister(const char *p8RegInfoMsg);
    /* iot application auto register. ex: ygqd_app */
    LIBIOTMQTT_EXPORT bool AutoRegisterAndAddDevice(const char *iotRegInfoMsg);
    LIBIOTMQTT_EXPORT int32_t InitialSDK(const char *profile, bool secureMode, CallBack eventCallBack);
    LIBIOTMQTT_EXPORT void CleanUpSDK(void); /* wait for a while before CleanUpSDK, so the remain user messages could be sent */
    LIBIOTMQTT_EXPORT void Login(IoTDeviceLogin deviceLogin);
    LIBIOTMQTT_EXPORT void BindDevice(const char *metaInfoMsg);
    LIBIOTMQTT_EXPORT void AddDevice(const char *subDevInfo);
    /* active sub device */
    LIBIOTMQTT_EXPORT void ActiveSubDevice(const char *subDevInfo);
    LIBIOTMQTT_EXPORT void UpdateDevice(const char *metaInfoMsg);
    LIBIOTMQTT_EXPORT void ReportDeviceStatus(const char *hardwareId, const char *devStatus);
    LIBIOTMQTT_EXPORT void SendMeasureMessage(const char *measureMsg);
    LIBIOTMQTT_EXPORT void SendAlertMessage(const char *alertMessage);
    LIBIOTMQTT_EXPORT void SendLocationMessage(const char *locationMessage);
/***
 * 功能：向平台上传指定文件
 * eventId: 此次调用的事件ID由应用传入
 * devIotId: 设备平台编号：如果为null，就默认是当前登录设备
 * localPaths: 待上传文件，不能为NULL
 * bizdata：附件附加命令参数（json格式），可以为空
 * description：上传文件描述信息 可以为空 
 * cmdName： 附件命令名称(bizData不为空,cmdName也不能为空)
 * 返回值：成功返回0，失败-1
 **/
//LIBIOTMQTT_EXPORT int SyncUploadFile(const char* eventId,const char* deviceId,const char* localPaths,\
		const char* bizData,const char* description,const char* cmdName);
// 日志上传
LIBIOTMQTT_EXPORT int SyncUploadLogFile(const char* eventId,const char* deviceId,const char* localPaths,\
		const char* bizData,const char* description,const char* cmdName);
// 图片上传
LIBIOTMQTT_EXPORT int SyncUploadImageFile(const char* eventId,const char* deviceId,const char* localPaths,\
		const char* bizData,const char* description,const char* cmdName);
//业务数据上传
LIBIOTMQTT_EXPORT int SyncUploadBusinessFile(const char* eventId,const char* deviceId,const char* localPaths,\
		const char* bizData,const char* description,const char* cmdName);
#ifdef __cplusplus
}
#endif

#endif /* IOT_MQTT_SDK_H */
