#pragma once


#define paramDelay(time) (uint32_t)( \
            (time & 0xC000) == 0xC000 ? (time & 0x3FFF) * 100 : \
            (time & 0xC000) == 0x0000 ? (time & 0x3FFF) * 1000 : \
            (time & 0xC000) == 0x4000 ? (time & 0x3FFF) * 60000 : \
            (time & 0xC000) == 0x8000 ? ((time & 0x3FFF) > 1000 ? 3600000 : \
                                         (time & 0x3FFF) * 3600000 ) : 0 )
                                             
#define ETS_ModuleId_NONE 0
#define ETS_ModuleId_BASE 1
#define ETS_ModuleId_NET 2
#define ETS_ModuleId_UCT 3
#define ETS_ModuleId_DMX 4
#define MAIN_FirmwareName "p3 DMX Gateway"
#define MAIN_OpenKnxId 0xFE
#define MAIN_ApplicationNumber 6
#define MAIN_ApplicationVersion 4
#define MAIN_ApplicationEncoding iso-8859-15
#define MAIN_ParameterSize 1581
#define MAIN_MaxKoNumber 257
#define MAIN_OrderNumber "OpenKnxDmxGateway"
#define BASE_ModuleVersion 25
#define NET_ModuleVersion 8
#define UCT_ModuleVersion 5
// Parameter with single occurrence


#define BASE_StartupDelayBase                     0      // 2 Bits, Bit 7-6
#define     BASE_StartupDelayBaseMask 0xC0
#define     BASE_StartupDelayBaseShift 6
#define BASE_StartupDelayTime                     0      // 14 Bits, Bit 13-0
#define     BASE_StartupDelayTimeMask 0x3FFF
#define     BASE_StartupDelayTimeShift 0
#define BASE_HeartbeatDelayBase                   2      // 2 Bits, Bit 7-6
#define     BASE_HeartbeatDelayBaseMask 0xC0
#define     BASE_HeartbeatDelayBaseShift 6
#define BASE_HeartbeatDelayTime                   2      // 14 Bits, Bit 13-0
#define     BASE_HeartbeatDelayTimeMask 0x3FFF
#define     BASE_HeartbeatDelayTimeShift 0
#define BASE_Timezone                             4      // 5 Bits, Bit 7-3
#define     BASE_TimezoneMask 0xF8
#define     BASE_TimezoneShift 3
#define BASE_CombinedTimeDate                     4      // 1 Bit, Bit 2
#define     BASE_CombinedTimeDateMask 0x04
#define     BASE_CombinedTimeDateShift 2
#define BASE_SummertimeAll                        4      // 2 Bits, Bit 1-0
#define     BASE_SummertimeAllMask 0x03
#define     BASE_SummertimeAllShift 0
#define BASE_SummertimeDE                         4      // 2 Bits, Bit 1-0
#define     BASE_SummertimeDEMask 0x03
#define     BASE_SummertimeDEShift 0
#define BASE_SummertimeWorld                      4      // 2 Bits, Bit 1-0
#define     BASE_SummertimeWorldMask 0x03
#define     BASE_SummertimeWorldShift 0
#define BASE_SummertimeKO                         4      // 2 Bits, Bit 1-0
#define     BASE_SummertimeKOMask 0x03
#define     BASE_SummertimeKOShift 0
#define BASE_TimezoneCustom                       5      // char*, 63 Byte
#define     BASE_TimezoneCustomLength 63
#define BASE_Latitude                            69      // float (4 Byte)
#define BASE_Longitude                           73      // float (4 Byte)
#define BASE_Diagnose                            78      // 1 Bit, Bit 7
#define     BASE_DiagnoseMask 0x80
#define     BASE_DiagnoseShift 7
#define BASE_Watchdog                            78      // 1 Bit, Bit 6
#define     BASE_WatchdogMask 0x40
#define     BASE_WatchdogShift 6
#define BASE_ReadTimeDate                        78      // 1 Bit, Bit 5
#define     BASE_ReadTimeDateMask 0x20
#define     BASE_ReadTimeDateShift 5
#define BASE_HeartbeatExtended                   78      // 1 Bit, Bit 4
#define     BASE_HeartbeatExtendedMask 0x10
#define     BASE_HeartbeatExtendedShift 4
#define BASE_InternalTime                        78      // 1 Bit, Bit 3
#define     BASE_InternalTimeMask 0x08
#define     BASE_InternalTimeShift 3
#define BASE_ManualSave                          78      // 3 Bits, Bit 2-0
#define     BASE_ManualSaveMask 0x07
#define     BASE_ManualSaveShift 0
#define BASE_PeriodicSave                        79      // 8 Bits, Bit 7-0
#define BASE_Info1LedFunc                        80      // 16 Bits, Bit 15-0
#define BASE_Info2LedFunc                        82      // 16 Bits, Bit 15-0
#define BASE_Info3LedFunc                        84      // 16 Bits, Bit 15-0
#define BASE_DefaultLedFunc                      86      // 1 Bit, Bit 7
#define     BASE_DefaultLedFuncMask 0x80
#define     BASE_DefaultLedFuncShift 7
#define BASE_Dummy                               109      // uint8_t
#define BASE_ModuleEnabled_NET                   110      // 1 Bit, Bit 6
#define     BASE_ModuleEnabled_NETMask 0x40
#define     BASE_ModuleEnabled_NETShift 6
#define BASE_ModuleEnabled_UCT                   110      // 1 Bit, Bit 5
#define     BASE_ModuleEnabled_UCTMask 0x20
#define     BASE_ModuleEnabled_UCTShift 5
#define BASE_ModuleEnabled_DMX                   110      // 1 Bit, Bit 4
#define     BASE_ModuleEnabled_DMXMask 0x10
#define     BASE_ModuleEnabled_DMXShift 4

// Zeitbasis
#define ParamBASE_StartupDelayBase                    ((knx.paramByte(BASE_StartupDelayBase) & BASE_StartupDelayBaseMask) >> BASE_StartupDelayBaseShift)
// Zeit
#define ParamBASE_StartupDelayTime                    (knx.paramWord(BASE_StartupDelayTime) & BASE_StartupDelayTimeMask)
// Zeit (in Millisekunden)
#define ParamBASE_StartupDelayTimeMS                  (paramDelay(knx.paramWord(BASE_StartupDelayTime)))
// Zeitbasis
#define ParamBASE_HeartbeatDelayBase                  ((knx.paramByte(BASE_HeartbeatDelayBase) & BASE_HeartbeatDelayBaseMask) >> BASE_HeartbeatDelayBaseShift)
// Zeit
#define ParamBASE_HeartbeatDelayTime                  (knx.paramWord(BASE_HeartbeatDelayTime) & BASE_HeartbeatDelayTimeMask)
// Zeit (in Millisekunden)
#define ParamBASE_HeartbeatDelayTimeMS                (paramDelay(knx.paramWord(BASE_HeartbeatDelayTime)))
// Zeitzone
#define ParamBASE_Timezone                            ((knx.paramByte(BASE_Timezone) & BASE_TimezoneMask) >> BASE_TimezoneShift)
// Empfangen über
#define ParamBASE_CombinedTimeDate                    ((bool)(knx.paramByte(BASE_CombinedTimeDate) & BASE_CombinedTimeDateMask))
// Sommerzeit ermitteln durch
#define ParamBASE_SummertimeAll                       (knx.paramByte(BASE_SummertimeAll) & BASE_SummertimeAllMask)
// Sommerzeit ermitteln durch
#define ParamBASE_SummertimeDE                        (knx.paramByte(BASE_SummertimeDE) & BASE_SummertimeDEMask)
// Sommerzeit ermitteln durch
#define ParamBASE_SummertimeWorld                     (knx.paramByte(BASE_SummertimeWorld) & BASE_SummertimeWorldMask)
// Sommerzeit ermitteln durch
#define ParamBASE_SummertimeKO                        (knx.paramByte(BASE_SummertimeKO) & BASE_SummertimeKOMask)
// POSIX TZ-String
#define ParamBASE_TimezoneCustom                      (knx.paramData(BASE_TimezoneCustom))
#define ParamBASE_TimezoneCustomStr                   (knx.paramString(BASE_TimezoneCustom, BASE_TimezoneCustomLength))
// Breitengrad
#define ParamBASE_Latitude                            (knx.paramFloat(BASE_Latitude, Float_Enc_IEEE754Single))
// Längengrad
#define ParamBASE_Longitude                           (knx.paramFloat(BASE_Longitude, Float_Enc_IEEE754Single))
// Diagnoseobjekt anzeigen
#define ParamBASE_Diagnose                            ((bool)(knx.paramByte(BASE_Diagnose) & BASE_DiagnoseMask))
// Watchdog aktivieren
#define ParamBASE_Watchdog                            ((bool)(knx.paramByte(BASE_Watchdog) & BASE_WatchdogMask))
// Bei Neustart vom Bus lesen
#define ParamBASE_ReadTimeDate                        ((bool)(knx.paramByte(BASE_ReadTimeDate) & BASE_ReadTimeDateMask))
// Erweitertes "In Betrieb"
#define ParamBASE_HeartbeatExtended                   ((bool)(knx.paramByte(BASE_HeartbeatExtended) & BASE_HeartbeatExtendedMask))
// InternalTime
#define ParamBASE_InternalTime                        ((bool)(knx.paramByte(BASE_InternalTime) & BASE_InternalTimeMask))
// Manuelles speichern
#define ParamBASE_ManualSave                          (knx.paramByte(BASE_ManualSave) & BASE_ManualSaveMask)
// Zyklisches speichern
#define ParamBASE_PeriodicSave                        (knx.paramByte(BASE_PeriodicSave))
// Info1
#define ParamBASE_Info1LedFunc                        (knx.paramWord(BASE_Info1LedFunc))
// Info2
#define ParamBASE_Info2LedFunc                        (knx.paramWord(BASE_Info2LedFunc))
// Info3
#define ParamBASE_Info3LedFunc                        (knx.paramWord(BASE_Info3LedFunc))
// 
#define ParamBASE_DefaultLedFunc                      ((bool)(knx.paramByte(BASE_DefaultLedFunc) & BASE_DefaultLedFuncMask))
// 
#define ParamBASE_Dummy                               (knx.paramByte(BASE_Dummy))
// NET
#define ParamBASE_ModuleEnabled_NET                   ((bool)(knx.paramByte(BASE_ModuleEnabled_NET) & BASE_ModuleEnabled_NETMask))
// UCT
#define ParamBASE_ModuleEnabled_UCT                   ((bool)(knx.paramByte(BASE_ModuleEnabled_UCT) & BASE_ModuleEnabled_UCTMask))
// DMX
#define ParamBASE_ModuleEnabled_DMX                   ((bool)(knx.paramByte(BASE_ModuleEnabled_DMX) & BASE_ModuleEnabled_DMXMask))

#define BASE_KoHeartbeat 1
#define BASE_KoTime 2
#define BASE_KoDate 3
#define BASE_KoDateTime 4
#define BASE_KoIsSummertime 5
#define BASE_KoManualSave 6
#define BASE_KoDiagnose 7

// In Betrieb
#define KoBASE_Heartbeat                           (knx.getGroupObject(BASE_KoHeartbeat))
// Uhrzeit
#define KoBASE_Time                                (knx.getGroupObject(BASE_KoTime))
// Datum
#define KoBASE_Date                                (knx.getGroupObject(BASE_KoDate))
// Uhrzeit/Datum
#define KoBASE_DateTime                            (knx.getGroupObject(BASE_KoDateTime))
// Sommerzeit aktiv
#define KoBASE_IsSummertime                        (knx.getGroupObject(BASE_KoIsSummertime))
// Speichern
#define KoBASE_ManualSave                          (knx.getGroupObject(BASE_KoManualSave))
// Diagnose
#define KoBASE_Diagnose                            (knx.getGroupObject(BASE_KoDiagnose))

#define NET_HostAddress                         114      // IP address, 4 Byte
#define NET_SubnetMask                          118      // IP address, 4 Byte
#define NET_GatewayAddress                      122      // IP address, 4 Byte
#define NET_NameserverAddress                   126      // IP address, 4 Byte
#define NET_CustomHostname                      130      // 1 Bit, Bit 7
#define     NET_CustomHostnameMask 0x80
#define     NET_CustomHostnameShift 7
#define NET_StaticIP                            130      // 1 Bit, Bit 6
#define     NET_StaticIPMask 0x40
#define     NET_StaticIPShift 6
#define NET_mDNS                                131      // 1 Bit, Bit 7
#define     NET_mDNSMask 0x80
#define     NET_mDNSShift 7
#define NET_HTTP                                131      // 1 Bit, Bit 6
#define     NET_HTTPMask 0x40
#define     NET_HTTPShift 6
#define NET_NTP                                 131      // 1 Bit, Bit 5
#define     NET_NTPMask 0x20
#define     NET_NTPShift 5
#define NET_OTAUpdate                           131      // 2 Bits, Bit 4-3
#define     NET_OTAUpdateMask 0x18
#define     NET_OTAUpdateShift 3
#define NET_MQTT                                131      // 1 Bit, Bit 2
#define     NET_MQTTMask 0x04
#define     NET_MQTTShift 2
#define NET_HostName                            132      // char*, 24 Byte
#define     NET_HostNameLength 24
#define NET_LanMode                             173      // 4 Bits, Bit 7-4
#define     NET_LanModeMask 0xF0
#define     NET_LanModeShift 4
#define NET_NTPServer                           174      // char*, 50 Byte
#define     NET_NTPServerLength 50
#define NET_MQTTServer                          225      // char*, 20 Byte
#define     NET_MQTTServerLength 20
#define NET_MQTTUsername                        246      // char*, 20 Byte
#define     NET_MQTTUsernameLength 20
#define NET_MQTTPassword                        267      // char*, 20 Byte
#define     NET_MQTTPasswordLength 20
#define NET_MQTTPrefix                          288      // char*, 20 Byte
#define     NET_MQTTPrefixLength 20
#define NET_MQTTPort                            309      // uint16_t
#define NET_MQTTTPRawData                       311      // 1 Bit, Bit 7
#define     NET_MQTTTPRawDataMask 0x80
#define     NET_MQTTTPRawDataShift 7
#define NET_MQTTMode                            311      // 1 Bit, Bit 6
#define     NET_MQTTModeMask 0x40
#define     NET_MQTTModeShift 6

// IP-Adresse
#define ParamNET_HostAddress                         (knx.paramInt(NET_HostAddress))
// Subnetzsmaske
#define ParamNET_SubnetMask                          (knx.paramInt(NET_SubnetMask))
// Standardgateway
#define ParamNET_GatewayAddress                      (knx.paramInt(NET_GatewayAddress))
// Nameserver
#define ParamNET_NameserverAddress                   (knx.paramInt(NET_NameserverAddress))
// Hostname anpassen
#define ParamNET_CustomHostname                      ((bool)(knx.paramByte(NET_CustomHostname) & NET_CustomHostnameMask))
// DHCP
#define ParamNET_StaticIP                            ((bool)(knx.paramByte(NET_StaticIP) & NET_StaticIPMask))
// mDNS
#define ParamNET_mDNS                                ((bool)(knx.paramByte(NET_mDNS) & NET_mDNSMask))
// Weberver
#define ParamNET_HTTP                                ((bool)(knx.paramByte(NET_HTTP) & NET_HTTPMask))
// NTP-Client
#define ParamNET_NTP                                 ((bool)(knx.paramByte(NET_NTP) & NET_NTPMask))
// OTA-Update
#define ParamNET_OTAUpdate                           ((knx.paramByte(NET_OTAUpdate) & NET_OTAUpdateMask) >> NET_OTAUpdateShift)
// MQTT
#define ParamNET_MQTT                                ((bool)(knx.paramByte(NET_MQTT) & NET_MQTTMask))
// Hostname
#define ParamNET_HostName                            (knx.paramData(NET_HostName))
#define ParamNET_HostNameStr                         (knx.paramString(NET_HostName, NET_HostNameLength))
// LAN-Modus
#define ParamNET_LanMode                             ((knx.paramByte(NET_LanMode) & NET_LanModeMask) >> NET_LanModeShift)
// Zeitserver
#define ParamNET_NTPServer                           (knx.paramData(NET_NTPServer))
#define ParamNET_NTPServerStr                        (knx.paramString(NET_NTPServer, NET_NTPServerLength))
// Server
#define ParamNET_MQTTServer                          (knx.paramData(NET_MQTTServer))
#define ParamNET_MQTTServerStr                       (knx.paramString(NET_MQTTServer, NET_MQTTServerLength))
// Benutzer
#define ParamNET_MQTTUsername                        (knx.paramData(NET_MQTTUsername))
#define ParamNET_MQTTUsernameStr                     (knx.paramString(NET_MQTTUsername, NET_MQTTUsernameLength))
// Passwort
#define ParamNET_MQTTPassword                        (knx.paramData(NET_MQTTPassword))
#define ParamNET_MQTTPasswordStr                     (knx.paramString(NET_MQTTPassword, NET_MQTTPasswordLength))
// Prefix
#define ParamNET_MQTTPrefix                          (knx.paramData(NET_MQTTPrefix))
#define ParamNET_MQTTPrefixStr                       (knx.paramString(NET_MQTTPrefix, NET_MQTTPrefixLength))
// Port
#define ParamNET_MQTTPort                            (knx.paramWord(NET_MQTTPort))
// Sende KNX TP Rohdaten
#define ParamNET_MQTTTPRawData                       ((bool)(knx.paramByte(NET_MQTTTPRawData) & NET_MQTTTPRawDataMask))
// Modus
#define ParamNET_MQTTMode                            ((bool)(knx.paramByte(NET_MQTTMode) & NET_MQTTModeMask))



#define DMX_Protocol                            312      // 8 Bits, Bit 7-0
#define DMX_Universe                            313      // uint8_t
#define DMX_NetTimeout                          314      // uint16_t
#define DMX_LedBrightness                       316      // uint8_t

// Netzwerkprotokoll
#define ParamDMX_Protocol                            (knx.paramByte(DMX_Protocol))
// Universum
#define ParamDMX_Universe                            (knx.paramByte(DMX_Universe))
// Rückfall auf KNX nach
#define ParamDMX_NetTimeout                          (knx.paramWord(DMX_NetTimeout))
// Maximale Helligkeit
#define ParamDMX_LedBrightness                       (knx.paramByte(DMX_LedBrightness))

#define DMX_KoActive 21
#define DMX_KoActiveState 22
#define DMX_KoAllOff 23
#define DMX_KoLightsState 24
#define DMX_KoNetState 25
#define DMX_KoFault 26

// DMX-Ausgabe
#define KoDMX_Active                              (knx.getGroupObject(DMX_KoActive))
// DMX-Ausgabe
#define KoDMX_ActiveState                         (knx.getGroupObject(DMX_KoActiveState))
// Alles aus
#define KoDMX_AllOff                              (knx.getGroupObject(DMX_KoAllOff))
// Licht an
#define KoDMX_LightsState                         (knx.getGroupObject(DMX_KoLightsState))
// Netzwerksteuerung aktiv
#define KoDMX_NetState                            (knx.getGroupObject(DMX_KoNetState))
// Störung
#define KoDMX_Fault                               (knx.getGroupObject(DMX_KoFault))

#define DMX_ChannelCount 16

// Parameter per channel
#define DMX_ParamBlockOffset 317
#define DMX_ParamBlockSize 79
#define DMX_ParamCalcIndex(index) (index + DMX_ParamBlockOffset + _channelIndex * DMX_ParamBlockSize)

#define DMX_ChName                               0      // char*, 40 Byte
#define     DMX_ChNameLength 40
#define DMX_ChStart                             40      // uint16_t
#define DMX_ChFade                              42      // uint16_t
#define DMX_ChDimTime                           44      // uint8_t
#define DMX_ChEnabled                           45      // 1 Bit, Bit 7
#define     DMX_ChEnabledMask 0x80
#define     DMX_ChEnabledShift 7
#define DMX_ChOnMode                            45      // 1 Bit, Bit 6
#define     DMX_ChOnModeMask 0x40
#define     DMX_ChOnModeShift 6
#define DMX_ChOrder                             45      // 3 Bits, Bit 5-3
#define     DMX_ChOrderMask 0x38
#define     DMX_ChOrderShift 3
#define DMX_ChType                              45      // 2 Bits, Bit 2-1
#define     DMX_ChTypeMask 0x06
#define     DMX_ChTypeShift 1
#define DMX_ChSplitWhite                        45      // 1 Bit, Bit 0
#define     DMX_ChSplitWhiteMask 0x01
#define     DMX_ChSplitWhiteShift 0
#define DMX_ChFxDuration                        46      // uint16_t
#define DMX_ChFxHold                            48      // uint16_t
#define DMX_ChFxMin                             50      // uint8_t
#define DMX_ChFxMax                             51      // uint8_t
#define DMX_ChFxPhase                           52      // uint8_t
#define DMX_ChFxType                            53      // 4 Bits, Bit 7-4
#define     DMX_ChFxTypeMask 0xF0
#define     DMX_ChFxTypeShift 4
#define DMX_ChFxRandom                          53      // 1 Bit, Bit 3
#define     DMX_ChFxRandomMask 0x08
#define     DMX_ChFxRandomShift 3
#define DMX_ChFxWhite                           53      // 1 Bit, Bit 2
#define     DMX_ChFxWhiteMask 0x04
#define     DMX_ChFxWhiteShift 2
#define DMX_ChFxAfter                           53      // 1 Bit, Bit 1
#define     DMX_ChFxAfterMask 0x02
#define     DMX_ChFxAfterShift 1
#define DMX_ChFxColors                          54      // uint8_t
#define DMX_ChFxColor1                          55      // 24 Bits, Bit 31-8
#define     DMX_ChFxColor1Mask 0xFFFFFF00
#define     DMX_ChFxColor1Shift 8
#define DMX_ChFxWhite1                          58      // uint8_t
#define DMX_ChFxColor2                          59      // 24 Bits, Bit 31-8
#define     DMX_ChFxColor2Mask 0xFFFFFF00
#define     DMX_ChFxColor2Shift 8
#define DMX_ChFxWhite2                          62      // uint8_t
#define DMX_ChFxColor3                          63      // 24 Bits, Bit 31-8
#define     DMX_ChFxColor3Mask 0xFFFFFF00
#define     DMX_ChFxColor3Shift 8
#define DMX_ChFxWhite3                          66      // uint8_t
#define DMX_ChFxColor4                          67      // 24 Bits, Bit 31-8
#define     DMX_ChFxColor4Mask 0xFFFFFF00
#define     DMX_ChFxColor4Shift 8
#define DMX_ChFxWhite4                          70      // uint8_t
#define DMX_ChFxColor5                          71      // 24 Bits, Bit 31-8
#define     DMX_ChFxColor5Mask 0xFFFFFF00
#define     DMX_ChFxColor5Shift 8
#define DMX_ChFxWhite5                          74      // uint8_t
#define DMX_ChFxColor6                          75      // 24 Bits, Bit 31-8
#define     DMX_ChFxColor6Mask 0xFFFFFF00
#define     DMX_ChFxColor6Shift 8
#define DMX_ChFxWhite6                          78      // uint8_t

// Beschreibung
#define ParamDMX_ChName                              (knx.paramData(DMX_ParamCalcIndex(DMX_ChName)))
#define ParamDMX_ChNameStr                           (knx.paramString(DMX_ParamCalcIndex(DMX_ChName), DMX_ChNameLength))
// DMX-Startadresse
#define ParamDMX_ChStart                             (knx.paramWord(DMX_ParamCalcIndex(DMX_ChStart)))
// Überblendzeit
#define ParamDMX_ChFade                              (knx.paramWord(DMX_ParamCalcIndex(DMX_ChFade)))
// Dimmzeit 0 bis 100 %
#define ParamDMX_ChDimTime                           (knx.paramByte(DMX_ParamCalcIndex(DMX_ChDimTime)))
// Kanal verwenden
#define ParamDMX_ChEnabled                           ((bool)(knx.paramByte(DMX_ParamCalcIndex(DMX_ChEnabled)) & DMX_ChEnabledMask))
// Helligkeit beim Einschalten
#define ParamDMX_ChOnMode                            ((bool)(knx.paramByte(DMX_ParamCalcIndex(DMX_ChOnMode)) & DMX_ChOnModeMask))
// Farbreihenfolge
#define ParamDMX_ChOrder                             ((knx.paramByte(DMX_ParamCalcIndex(DMX_ChOrder)) & DMX_ChOrderMask) >> DMX_ChOrderShift)
// Leuchtentyp
#define ParamDMX_ChType                              ((knx.paramByte(DMX_ParamCalcIndex(DMX_ChType)) & DMX_ChTypeMask) >> DMX_ChTypeShift)
// Farbobjekte
#define ParamDMX_ChSplitWhite                        ((bool)(knx.paramByte(DMX_ParamCalcIndex(DMX_ChSplitWhite)) & DMX_ChSplitWhiteMask))
// Dauer
#define ParamDMX_ChFxDuration                        (knx.paramWord(DMX_ParamCalcIndex(DMX_ChFxDuration)))
// Standzeit je Farbe
#define ParamDMX_ChFxHold                            (knx.paramWord(DMX_ParamCalcIndex(DMX_ChFxHold)))
// Minimalwert (0 bis 255)
#define ParamDMX_ChFxMin                             (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxMin)))
// Maximalwert (0 bis 255)
#define ParamDMX_ChFxMax                             (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxMax)))
// Versatz im Ablauf
#define ParamDMX_ChFxPhase                           (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxPhase)))
// Effekt bei Start
#define ParamDMX_ChFxType                            ((knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxType)) & DMX_ChFxTypeMask) >> DMX_ChFxTypeShift)
// Zufällige Umkehrpunkte
#define ParamDMX_ChFxRandom                          ((bool)(knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxRandom)) & DMX_ChFxRandomMask))
// Weißkanal mitbewegen
#define ParamDMX_ChFxWhite                           ((bool)(knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxWhite)) & DMX_ChFxWhiteMask))
// Nach dem Stoppen
#define ParamDMX_ChFxAfter                           ((bool)(knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxAfter)) & DMX_ChFxAfterMask))
// Anzahl Farben
#define ParamDMX_ChFxColors                          (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxColors)))
// Farbe 1
#define ParamDMX_ChFxColor1                          ((knx.paramInt(DMX_ParamCalcIndex(DMX_ChFxColor1)) & DMX_ChFxColor1Mask) >> DMX_ChFxColor1Shift)
// Farbe 1: Weißanteil (0 bis 255)
#define ParamDMX_ChFxWhite1                          (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxWhite1)))
// Farbe 2
#define ParamDMX_ChFxColor2                          ((knx.paramInt(DMX_ParamCalcIndex(DMX_ChFxColor2)) & DMX_ChFxColor2Mask) >> DMX_ChFxColor2Shift)
// Farbe 2: Weißanteil (0 bis 255)
#define ParamDMX_ChFxWhite2                          (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxWhite2)))
// Farbe 3
#define ParamDMX_ChFxColor3                          ((knx.paramInt(DMX_ParamCalcIndex(DMX_ChFxColor3)) & DMX_ChFxColor3Mask) >> DMX_ChFxColor3Shift)
// Farbe 3: Weißanteil (0 bis 255)
#define ParamDMX_ChFxWhite3                          (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxWhite3)))
// Farbe 4
#define ParamDMX_ChFxColor4                          ((knx.paramInt(DMX_ParamCalcIndex(DMX_ChFxColor4)) & DMX_ChFxColor4Mask) >> DMX_ChFxColor4Shift)
// Farbe 4: Weißanteil (0 bis 255)
#define ParamDMX_ChFxWhite4                          (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxWhite4)))
// Farbe 5
#define ParamDMX_ChFxColor5                          ((knx.paramInt(DMX_ParamCalcIndex(DMX_ChFxColor5)) & DMX_ChFxColor5Mask) >> DMX_ChFxColor5Shift)
// Farbe 5: Weißanteil (0 bis 255)
#define ParamDMX_ChFxWhite5                          (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxWhite5)))
// Farbe 6
#define ParamDMX_ChFxColor6                          ((knx.paramInt(DMX_ParamCalcIndex(DMX_ChFxColor6)) & DMX_ChFxColor6Mask) >> DMX_ChFxColor6Shift)
// Farbe 6: Weißanteil (0 bis 255)
#define ParamDMX_ChFxWhite6                          (knx.paramByte(DMX_ParamCalcIndex(DMX_ChFxWhite6)))

// deprecated
#define DMX_KoOffset 50

// Communication objects per channel (multiple occurrence)
#define DMX_KoBlockOffset 50
#define DMX_KoBlockSize 13

#define DMX_KoCalcNumber(index) (index + DMX_KoBlockOffset + _channelIndex * DMX_KoBlockSize)
#define DMX_KoCalcIndex(number) ((number >= DMX_KoCalcNumber(0) && number < DMX_KoCalcNumber(DMX_KoBlockSize)) ? (number - DMX_KoBlockOffset) % DMX_KoBlockSize : -1)
#define DMX_KoCalcChannel(number) ((number >= DMX_KoBlockOffset && number < DMX_KoBlockOffset + DMX_ChannelCount * DMX_KoBlockSize) ? (number - DMX_KoBlockOffset) / DMX_KoBlockSize : -1)

#define DMX_KoChSwitch 0
#define DMX_KoChDim 1
#define DMX_KoChBrightness 2
#define DMX_KoChColor 3
#define DMX_KoChSwitchState 4
#define DMX_KoChBrightnessState 5
#define DMX_KoChColorState 6
#define DMX_KoChWhite 7
#define DMX_KoChWhiteState 8
#define DMX_KoChFxStart 9
#define DMX_KoChFxSelect 10
#define DMX_KoChFxState 11
#define DMX_KoChFxNumber 12

// Schalten
#define KoDMX_ChSwitch                            (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChSwitch)))
// Dimmen
#define KoDMX_ChDim                               (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChDim)))
// Helligkeit
#define KoDMX_ChBrightness                        (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChBrightness)))
// Farbe
#define KoDMX_ChColor                             (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChColor)))
// Status Schalten
#define KoDMX_ChSwitchState                       (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChSwitchState)))
// Status Helligkeit
#define KoDMX_ChBrightnessState                   (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChBrightnessState)))
// Status Farbe
#define KoDMX_ChColorState                        (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChColorState)))
// Weiß
#define KoDMX_ChWhite                             (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChWhite)))
// Status Weiß
#define KoDMX_ChWhiteState                        (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChWhiteState)))
// Effekt Start/Stopp
#define KoDMX_ChFxStart                           (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChFxStart)))
// Effekt wählen
#define KoDMX_ChFxSelect                          (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChFxSelect)))
// Status Effekt aktiv
#define KoDMX_ChFxState                           (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChFxState)))
// Status Effektnummer
#define KoDMX_ChFxNumber                          (knx.getGroupObject(DMX_KoCalcNumber(DMX_KoChFxNumber)))


// enumeration types


#ifdef MAIN_FirmwareRevision
#ifndef FIRMWARE_REVISION
#define FIRMWARE_REVISION MAIN_FirmwareRevision
#endif
#endif
#ifdef MAIN_FirmwareName
#ifndef FIRMWARE_NAME
#define FIRMWARE_NAME MAIN_FirmwareName
#endif
#endif
