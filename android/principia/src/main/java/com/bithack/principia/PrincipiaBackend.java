package com.bithack.principia;

public class PrincipiaBackend
{
    public static native int getLevelVersion();
    public static native String getCookies();
    public static native String getCommunityHost();

    public static native void addAction(int id, String action_string);
    public static native void addActionAsInt(int action_id, long action_data);
    public static native void addActionAsTriple(int action_id, long data1, long data2, long data3);

    public static native String getPropertyString(int property_index);
    public static native void setPropertyInt(int property_index, long value);
    public static native void setPropertyString(int property_index, String value);

    public static native boolean getSettingBool(String setting_name);
    public static native void setSetting(String setting_name, boolean value);
    public static native void focusGL(boolean f);

    public static native void login(String username, String password);
    public static native void register(String username, String email, String password);

    public static native String getLevelName();
    public static native String getLevelDescription();

    public static native void setLevelLocked(boolean state);

    public static native void setarg(String arg);

    public static native void textEditDone(String text);

    public static native String getLevels(int level_type);

    public static native void setLevelName(String name);
    public static native void setLevelDescription(String descr);
    public static native boolean isPaused();
    public static native void setPaused(boolean b);

    public static native void fixed();
}
