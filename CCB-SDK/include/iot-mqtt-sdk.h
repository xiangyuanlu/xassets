#ifndef IOT_MQTT_SDK_H
#define IOT_MQTT_SDK_H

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
        long int EventTime;
        char *EventData;
        char UserAppId[64];
    } AsyncEvent;

    typedef enum SECURITY_MODE
    {
        NO_ENCRYPT_MODE = 0,
        XUTILS_ENCRYPT_MODE, //广开安全
        AES_ENCRYPT_MODE     //自定义安全
    } SECURITY_MODE;
        
    typedef void (*CallBack)(AsyncEvent asyncEventData);

    typedef enum{
        DB_FILE=0,
        UPGRADE_FILE,
    } FILE_TYPE; // 设置文件路径的类型

    /* user should handle signals */
    LIBIOTMQTT_EXPORT void SetCfgPath(const char *path);
    LIBIOTMQTT_EXPORT const char *CurrentVersion(void);
    LIBIOTMQTT_EXPORT int GetErrorCode(void);
    /* generate device id by unique id and app id, need to release the returned pointer */
    LIBIOTMQTT_EXPORT const char *GenerateDeviceId(const char *uniqueId, const char *appId);
    /* generate event id by device id, need to release the returned pointer */
    LIBIOTMQTT_EXPORT const char *GenerateEventId(const char *deviceId);
    /* P8 application auto register */
    LIBIOTMQTT_EXPORT char AutoRegister(const char *p8RegInfoMsg);
    /* iot application auto register. ex: ygqd_app */
    LIBIOTMQTT_EXPORT char AutoRegisterAndAddDevice(const char *iotRegInfoMsg);
    LIBIOTMQTT_EXPORT int InitialSDK(const char *profile, SECURITY_MODE secureMode, CallBack eventCallBack);
    LIBIOTMQTT_EXPORT void CleanUpSDK(void); /* wait for a while before CleanUpSDK, so the remain user messages could be sent */
    LIBIOTMQTT_EXPORT void Login(IoTDeviceLogin deviceLogin);
    LIBIOTMQTT_EXPORT void BindDevice(const char *metaInfoMsg);
    LIBIOTMQTT_EXPORT void AddDevice(const char *subDevInfo);
    /* active sub device */
    LIBIOTMQTT_EXPORT void ActiveSubDevice(const char *subDevInfo);
    LIBIOTMQTT_EXPORT void UpdateDevice(const char *metaInfoMsg);
    LIBIOTMQTT_EXPORT void AddOrUpdateSubDevice(const char *metaInfoMsg, char isAdd);
    LIBIOTMQTT_EXPORT void ReportDeviceStatus(const char *hardwareId, const char *devStatus);
    LIBIOTMQTT_EXPORT void SendMeasureMessage(const char *measureMsg);
    LIBIOTMQTT_EXPORT void SendAlertMessage(const char *alertMessage);
    LIBIOTMQTT_EXPORT void SendLocationMessage(const char *locationMessage);
    LIBIOTMQTT_EXPORT void SendUpgradeState(const char* request);
    LIBIOTMQTT_EXPORT int SetFilePath(const char *dbPath, const FILE_TYPE fileType);
/***
 * 发送指令回复
 * eventId： 接收平台命令的事件ID（必须）
 * data：Json格式的字符串（必须）
 **/
    LIBIOTMQTT_EXPORT void SendCmdReply(const char* eventId, const char* reply);

/***
* 发送普通指令回复
* eventId： 接收平台命令的事件ID（必须）
* data：Json格式的字符串（必须）
**/
    LIBIOTMQTT_EXPORT void SendCommonCmdReply(const char* eventId, const char* reply);
    
/**
 * 发送设备属性
 * eventID：接收平台命令的时间ID, 主动上传为空
 * hardwareId：如果为空，表示当前登陆设备，否则为子设备
 * properties：jsonArray字符串
 **/
    LIBIOTMQTT_EXPORT void PostProperties(const char*eventId, const char* hardwareId, const char* properties);

#ifdef __cplusplus
}
#endif

#endif /* IOT_MQTT_SDK_H */
