package com.bithack.principia;

public class PrincipiaBackend
{
    public static native String getCookies();
    public static native String getCommunityHost();

    public static native void addActionAsInt(int action_id, long action_data);

    public static native String getPropertyString(int property_index);
    public static native void setPropertyInt(int property_index, long value);
    public static native void setPropertyString(int property_index, String value);

    public static native void focusGL(boolean f);

    public static native void login(String username, String password);
    public static native void register(String username, String email, String password);

    public static native void setarg(String arg);

    public static native void textEditDone(String text);


    public static native boolean isPaused();
    public static native void setPaused(boolean b);

}
