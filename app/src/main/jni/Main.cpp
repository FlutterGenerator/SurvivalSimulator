#include <list>
#include <vector>
#include <string.h>
#include <pthread.h>
#include <thread>
#include <cstring>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>

#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.h"

#include "KittyMemory/MemoryPatch.h"
#include "Menu/Setup.h"
#include "Hooks.h"

struct My_Patches {
    MemoryPatch NoKick1, NoKick2, Godmode, GodmodeFall, Stamina;
} hexPatches;

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {  
     
            OBFUSCATE("Category_ Game Menu"), 
            
            OBFUSCATE("1_Toggle_ Free Shop"),
            OBFUSCATE("2_Toggle_ Anti Kick"),
            OBFUSCATE("3_Toggle_ No Ads"),  
            
            OBFUSCATE("Category_ Esp Menu"),
            
            OBFUSCATE("100_Toggle_ Enable ESP"),
            OBFUSCATE("102_Toggle_ ESP Line"),
            OBFUSCATE("103_Toggle_ ESP Box"), 
		
            OBFUSCATE("Category_ Player Menu"),
			
            OBFUSCATE("20_Toggle_ Godmode"),
            OBFUSCATE("21_Toggle_ Infinite Stamina"),
            OBFUSCATE("22_SeekBar_Speed_0_50"),
            OBFUSCATE("23_SeekBar_Jump Height_0_50"),
            OBFUSCATE("24_SeekBar_Gravity_0_50"),
            OBFUSCATE("25_SeekBar_Enemy Size_1_50"),
			
			OBFUSCATE("Category_ Aim Menu"),
			
            OBFUSCATE("91_Toggle_ Aimbot"),
            OBFUSCATE("90_Toggle_ Telekill"),
            OBFUSCATE("92_SeekBar_Aimbot Fov_0_360"),
            
    };
    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

void Changes(JNIEnv *env, jclass clazz, jobject obj,
                                        jint featNum, jstring featName, jint value,
                                        jboolean boolean, jstring str) {
   
    switch (featNum) {
		case 1:
			FreeCraft = boolean;
			break;
			case 2:
			NoKick = boolean;
        if (NoKick) {///KickPlayer     ///KickRPC
            hexPatches.NoKick1 = MemoryPatch::createWithHex("libil2cpp.so",0x5FCB28,"00F020E31EFF2FE1");
			hexPatches.NoKick2 = MemoryPatch::createWithHex("libil2cpp.so",0x5FD5F8,"00F020E31EFF2FE1");
			
            hexPatches.NoKick1.Modify();
			hexPatches.NoKick2.Modify();
            } else {
            hexPatches.NoKick1.Restore();
			hexPatches.NoKick2.Restore();
            }
            break;
		case 3:
			NoAds = boolean;
			break;
			
			case 20:
			Godmode = boolean;
        if (Godmode) {///GiveDamageRPC    ///On_Landed
		    hexPatches.GodmodeFall = MemoryPatch::createWithHex("libil2cpp.so",0x6546F4,"00F020E31EFF2FE1");
            hexPatches.Godmode = MemoryPatch::createWithHex("libil2cpp.so",0x6560A8,"00F020E31EFF2FE1");
			
			hexPatches.GodmodeFall.Modify();
            hexPatches.Godmode.Modify();
            } else {
			hexPatches.GodmodeFall.Modify();
            hexPatches.Godmode.Restore();
            }
            break;
			
			case 21:
			Stamina = boolean;
        if (Stamina) {///ModifyStamina
            hexPatches.Stamina = MemoryPatch::createWithHex("libil2cpp.so",0x655F08,"00F020E31EFF2FE1");
			
            hexPatches.Stamina.Modify();
            } else {
            hexPatches.Stamina.Restore();
            }
            break;
			case 22:
				Speed = value;
				break;
			case 23:
				Jump = value;
				break;
			case 24:
				Gravity = value;
				break;
			case 25:
				PlayerSize = value;
				break;
						
		case 90:
		    Telekill = boolean;
          break;
		  case 91:
		    Aimbot = boolean;
          break;
		 case 92:
		     MaxAngle = value;
		     break;
        case 100:
		    isESP = boolean;
          break;
		case 102:
			isESPLine = boolean;
			break;
	    case 103:
			isESPBox = boolean;
			break;
    }
}

int RegisterMenu(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Icon"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(Icon)},
            {OBFUSCATE("IconWebViewData"),  OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(IconWebViewData)},
            {OBFUSCATE("IsGameLibLoaded"),  OBFUSCATE("()Z"), reinterpret_cast<void *>(isGameLibLoaded)},
            {OBFUSCATE("Init"),  OBFUSCATE("(Landroid/content/Context;Landroid/widget/TextView;Landroid/widget/TextView;)V"), reinterpret_cast<void *>(Init)},
            {OBFUSCATE("SettingsList"),  OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(SettingsList)},
            {OBFUSCATE("GetFeatureList"),  OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(GetFeatureList)},
    };

    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Menu"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterPreferences(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Changes"), OBFUSCATE("(Landroid/content/Context;ILjava/lang/String;IZLjava/lang/String;)V"), reinterpret_cast<void *>(Changes)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Preferences"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterMain(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("CheckOverlayPermission"), OBFUSCATE("(Landroid/content/Context;)V"), reinterpret_cast<void *>(CheckOverlayPermission)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Main"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;

    return JNI_OK;
}

extern "C"
JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env;
    vm->GetEnv((void **) &env, JNI_VERSION_1_6);
    if (RegisterMenu(env) != 0)
        return JNI_ERR;
    if (RegisterPreferences(env) != 0)
        return JNI_ERR;
    if (RegisterMain(env) != 0)
        return JNI_ERR;
    return JNI_VERSION_1_6;
}
