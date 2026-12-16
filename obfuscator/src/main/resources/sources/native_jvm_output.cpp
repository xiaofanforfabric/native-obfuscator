#include "native_jvm.hpp"
#include "native_jvm_output.hpp"
#include "string_pool.hpp"

$includes

namespace native_jvm {

    typedef void (* reg_method)(JNIEnv *,jclass);

    reg_method reg_methods[$class_count];

    void register_for_class(JNIEnv *env, jclass, jint id, jclass clazz) {
        reg_methods[id](env, clazz);
    }

    void prepare_lib(JNIEnv *env) {
        utils::init_utils(env);
        if (env->ExceptionCheck())
            return;

        char* string_pool = string_pool::get_pool();

        // ---- 隐藏类的 DefineClass 要定义进「loader 类所在的类加载器」----
        //
        // 以前这里传 nullptr —— JNI 的 nullptr 表示 bootstrap 加载器。
        // 大多数情况下没问题(所有加载器都向上委派到 bootstrap)。
        //
        // 但 Forge 的 SecureModuleClassLoader(**不**向 bootstrap 委派,只在
        // 自己 module 的包里找,找不到就 ClassNotFoundException)就看不见
        // bootstrap 里定义的类 → AbstractMapEntry.<clinit> 调
        // special_clinit_0_10 时报 NoClassDefFoundError: cbvonjom/bmgftbgz0。
        //
        // 改成:拿 loader 类(cbvonjom.fvqlmbuy,和 AbstractMapEntry 同属 mod)
        // 的 ClassLoader,把隐藏类定义进那个加载器 —— 它与业务类同源,必然可见。
        jobject hidden_loader = nullptr;
        {
            jclass loader_cls = env->FindClass("$native_dir/$loader_name");
            if (loader_cls != nullptr) {
                jclass class_cls = env->FindClass("java/lang/Class");
                if (class_cls != nullptr) {
                    jmethodID get_cl = env->GetMethodID(class_cls, "getClassLoader",
                                                        "()Ljava/lang/ClassLoader;");
                    if (get_cl != nullptr) {
                        hidden_loader = env->CallObjectMethod(loader_cls, get_cl);
                    }
                    env->DeleteLocalRef(class_cls);
                }
                env->DeleteLocalRef(loader_cls);
            }
        }
        if (env->ExceptionCheck()) {
            return;
        }

$register_code

        if (env->ExceptionCheck())
            return;

        char method_name[] = "registerNativesForClass";
        char method_desc[] = "(ILjava/lang/Class;)V";
        JNINativeMethod loader_methods[] = {
            { (char *) method_name, (char *) method_desc, (void *)&register_for_class }
        };
        env->RegisterNatives(env->FindClass("$native_dir/$loader_name"), loader_methods, 1);
    }
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env = nullptr;
    vm->GetEnv((void **)&env, JNI_VERSION_1_8);
    native_jvm::prepare_lib(env);
    return JNI_VERSION_1_8;
}
