package by.radioegor146.source;

import by.radioegor146.Util;

public class MainSourceBuilder {

    private final StringBuilder includes;
    private final StringBuilder registerMethods;

    public MainSourceBuilder() {
        includes = new StringBuilder();
        registerMethods = new StringBuilder();
    }

    public void addHeader(String hppFilename) {
        includes.append(String.format("#include \"output/%s\"\n", hppFilename));
    }

    public void registerClassMethods(int classId, String escapedClassName) {
        registerMethods.append(String.format(
                "        reg_methods[%d] = &(native_jvm::classes::__ngen_%s::__ngen_register_methods);\n",
                classId, escapedClassName));
    }

    public void registerDefine(String stringPooledClassName, String classFileName) {
        // 第三参从 nullptr(bootstrap 加载器)改为 hidden_loader ——
        // 即 loader 类的 ClassLoader(见 native_jvm_output.cpp 模板里的说明)。
        // Forge 的 SecureModuleClassLoader 不向 bootstrap 委派,用 nullptr
        // 定义出来的隐藏类它看不见。
        registerMethods.append(String.format(
                "        env->DeleteLocalRef(env->DefineClass(%s, hidden_loader, native_jvm::data::__ngen_%s::get_class_data(), native_jvm::data::__ngen_%s::get_class_data_length()));\n",
                stringPooledClassName,
                classFileName,
                classFileName
        ));
    }

    public String build(String nativeDir, int classCount, String loaderName) {
        String template = Util.readResource("sources/native_jvm_output.cpp");
        return Util.dynamicFormat(template, Util.createMap(
                "register_code", registerMethods,
                "includes", includes,
                "native_dir", nativeDir,
                "loader_name", loaderName,
                "class_count", Math.max(1, classCount)
        ));
    }
}
