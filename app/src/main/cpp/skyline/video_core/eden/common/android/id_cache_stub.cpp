// Stub mínimo — usa dlopen para JNI_GetCreatedJavaVMs (libnativehelper só existe API 31+,
// mas está no system do Android em todas as versões).
#include <jni.h>
#include <dlfcn.h>
#include "common/android/id_cache.h"

namespace Common::Android {

using GetCreatedJavaVMsFn = jint (*)(JavaVM**, jsize, jsize*);

static GetCreatedJavaVMsFn LoadGetCreatedJavaVMs() {
    static GetCreatedJavaVMsFn fn = nullptr;
    static bool tried = false;
    if (tried) return fn;
    tried = true;

    // Tenta carregar a libnativehelper do system (funciona em Android 21+)
    void* handle = dlopen("libnativehelper.so", RTLD_NOW);
    if (!handle) handle = dlopen("libnativeloader.so", RTLD_NOW);
    if (handle) {
        fn = reinterpret_cast<GetCreatedJavaVMsFn>(dlsym(handle, "JNI_GetCreatedJavaVMs"));
    }
    return fn;
}

JNIEnv* GetEnvForThread() {
    static JavaVM* s_java_vm = nullptr;
    if (!s_java_vm) {
        auto fn = LoadGetCreatedJavaVMs();
        if (fn) {
            jsize count = 0;
            fn(&s_java_vm, 1, &count);
        }
    }
    thread_local JNIEnv* env = nullptr;
    if (!env && s_java_vm) {
        s_java_vm->AttachCurrentThread(&env, nullptr);
    }
    return env;
}

void Initialize(JavaVM* vm, JNIEnv* env) { (void)vm; (void)env; }

jclass GetNativeLibraryClass() { return nullptr; }
jclass GetDiskCacheProgressClass() { return nullptr; }
jclass GetDiskCacheLoadCallbackStageClass() { return nullptr; }
jclass GetGameDirClass() { return nullptr; }
jmethodID GetGameDirConstructor() { return nullptr; }
jmethodID GetDiskCacheLoadProgress() { return nullptr; }
jmethodID GetCopyToStorage() { return nullptr; }
jmethodID GetFileExists() { return nullptr; }
jmethodID GetFileExtension() { return nullptr; }
jmethodID GetExitEmulationActivity() { return nullptr; }
jmethodID GetOnEmulationStarted() { return nullptr; }
jmethodID GetOnEmulationStopped() { return nullptr; }
jmethodID GetOnProgramChanged() { return nullptr; }
jclass GetGameClass() { return nullptr; }
jmethodID GetGameConstructor() { return nullptr; }
jfieldID GetGameTitleField() { return nullptr; }
jfieldID GetGamePathField() { return nullptr; }
jfieldID GetGameProgramIdField() { return nullptr; }
jfieldID GetGameDeveloperField() { return nullptr; }
jfieldID GetGameVersionField() { return nullptr; }
jfieldID GetGameIsHomebrewField() { return nullptr; }
jclass GetStringClass() { return nullptr; }
jclass GetPairClass() { return nullptr; }
jmethodID GetPairConstructor() { return nullptr; }
jfieldID GetPairFirstField() { return nullptr; }
jfieldID GetPairSecondField() { return nullptr; }
jclass GetOverlayControlDataClass() { return nullptr; }
jmethodID GetOverlayControlDataConstructor() { return nullptr; }
jfieldID GetOverlayControlDataIdField() { return nullptr; }
jfieldID GetOverlayControlDataEnabledField() { return nullptr; }
jfieldID GetOverlayControlDataIndividualScaleField() { return nullptr; }
jfieldID GetOverlayControlDataLandscapePositionField() { return nullptr; }
jfieldID GetOverlayControlDataPortraitPositionField() { return nullptr; }
jfieldID GetOverlayControlDataFoldablePositionField() { return nullptr; }
jclass GetPatchClass() { return nullptr; }
jmethodID GetPatchConstructor() { return nullptr; }
jfieldID GetPatchEnabledField() { return nullptr; }
jfieldID GetPatchNameField() { return nullptr; }
jfieldID GetPatchVersionField() { return nullptr; }
jfieldID GetPatchTypeField() { return nullptr; }
jfieldID GetPatchProgramIdField() { return nullptr; }
jfieldID GetPatchTitleIdField() { return nullptr; }
jclass GetDoubleClass() { return nullptr; }
jmethodID GetDoubleConstructor() { return nullptr; }
jmethodID GetDoubleValueMethod() { return nullptr; }
jclass GetIntegerClass() { return nullptr; }
jmethodID GetIntegerConstructor() { return nullptr; }
jmethodID GetIntegerValueMethod() { return nullptr; }
jclass GetBooleanClass() { return nullptr; }
jmethodID GetBooleanConstructor() { return nullptr; }
jmethodID GetBooleanValueMethod() { return nullptr; }
jclass GetPlayerInputClass() { return nullptr; }
jmethodID GetPlayerInputConstructor() { return nullptr; }
jfieldID GetPlayerInputConnectedField() { return nullptr; }
jfieldID GetPlayerInputButtonsField() { return nullptr; }
jfieldID GetPlayerInputAnalogsField() { return nullptr; }
jfieldID GetPlayerInputMotionsField() { return nullptr; }
jfieldID GetPlayerInputVibrationEnabledField() { return nullptr; }
jfieldID GetPlayerInputVibrationStrengthField() { return nullptr; }
jfieldID GetPlayerInputBodyColorLeftField() { return nullptr; }
jfieldID GetPlayerInputBodyColorRightField() { return nullptr; }
jfieldID GetPlayerInputButtonColorLeftField() { return nullptr; }
jfieldID GetPlayerInputButtonColorRightField() { return nullptr; }
jfieldID GetPlayerInputProfileNameField() { return nullptr; }
jfieldID GetPlayerInputUseSystemVibratorField() { return nullptr; }
jclass GetYuzuInputDeviceInterface() { return nullptr; }
jmethodID GetYuzuDeviceGetName() { return nullptr; }
jmethodID GetYuzuDeviceGetGUID() { return nullptr; }
jmethodID GetYuzuDeviceGetPort() { return nullptr; }
jmethodID GetYuzuDeviceGetSupportsVibration() { return nullptr; }
jmethodID GetYuzuDeviceVibrate() { return nullptr; }
jmethodID GetYuzuDeviceGetAxes() { return nullptr; }
jmethodID GetYuzuDeviceHasKeys() { return nullptr; }
jmethodID GetAddNetPlayMessage() { return nullptr; }
jmethodID ClearChat() { return nullptr; }

} // namespace Common::Android
