package com.bithack.principia;

import android.app.Dialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.view.WindowManager;
import android.widget.Toast;

import java.util.ArrayList;

import org.libsdl.app.SDLActivity;

import java.util.List;

public class PrincipiaActivity extends SDLActivity implements View.OnSystemUiVisibilityChangeListener, DialogInterface.OnDismissListener, DialogInterface.OnShowListener {
    private static final String TAG = "PrincipiaActivity";

    public static int num_dialogs = 0;

    public static final int DIALOG_LUASCRIPT        = 141;
    public static final int DIALOG_LOGIN            = 301;
    public static final int DIALOG_REGISTER         = 303;

    public static final int CLOSE_REGISTER_DIALOG        = 202;
    public static final int DISABLE_REGISTER_LOADER      = 203;

    public WebViewManager webman;

    @Override
    protected String[] getLibraries() {
        return new String[] {
            "principia"
        };
    }

    public static PrincipiaActivity mSingleton;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        mSingleton = this;

        super.onCreate(savedInstanceState);

        try {
            webman = new WebViewManager();
        } catch (Exception e) {
            Log.e(TAG, "Failed to init webview: "+e);
        }

        this.handle_intent(this.getIntent());
    }

    public static void message(final String s, final int longd) {
        SDLActivity.showToast(s, longd, -1, 0, 0);
    }

    public static void open_url(final String url) {
        mSingleton.webman.open_url(url);
    }

    public static void open_dialog(final int num) {
        SDLActivity.mSingleton.runOnUiThread(() -> {
            SDLActivity.mSingleton.showDialog(num);
        });
    }

    public static void open_text_edit(final String text) {
        TextEditDialog.run(text);
    }

    @Override
    protected Dialog onCreateDialog(int num) {
        Dialog d = null;

        if (num == CLOSE_REGISTER_DIALOG) {
            SDLActivity.mSingleton.runOnUiThread(
                () -> RegisterDialog.get_dialog().dismiss());
            return null;
        }

        if (num == DISABLE_REGISTER_LOADER) {
            SDLActivity.mSingleton.runOnUiThread(
                () -> RegisterDialog.progressbar.setVisibility(View.GONE));
            return null;
        }

        if (num == DIALOG_LUASCRIPT)
            d = ScriptDialog.get_dialog();
        else if (num == DIALOG_LOGIN)
            d = LoginDialog.get_dialog();
        else if (num == DIALOG_REGISTER)
            d = RegisterDialog.get_dialog();

        if (d != null && d.getWindow() != null)
            d.getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN);

        return d;
    }

    @Override
    public void onPrepareDialog(int d, Dialog dialog, Bundle bundle) {
        if (d == DIALOG_LUASCRIPT)
            ScriptDialog.prepare(dialog);

        if (d != DIALOG_LOGIN && d != DIALOG_REGISTER)
            dialog.setOnShowListener(this);

        // Dialogs that need to dismiss HARD
        dialog.setOnDismissListener(this);
    }

    public void onDismiss(DialogInterface dialog) {
        Log.v(TAG, "dialog onDismiss called");
        num_dialogs --;
        if (num_dialogs <= 0){
            num_dialogs = 0;
            PrincipiaBackend.focusGL(true);
        }
    }

    public void onShow(DialogInterface dialog) {
        Log.v(TAG, "dialog onShow called");
        num_dialogs++;
        if (num_dialogs == 1)
            PrincipiaBackend.focusGL(false);
    }

    public static void on_show(DialogInterface dialog) {
        Log.v(TAG, "dialog onShow called");
        num_dialogs++;
        if (num_dialogs == 1)
            PrincipiaBackend.focusGL(false);
    }

    private void handle_intent(Intent i) {
        if (i != null && i.getScheme() != null && i.getScheme().equals("principia"))
            PrincipiaBackend.setarg(i.getDataString());
    }

    @Override
    public void onNewIntent(Intent i) {
        super.onNewIntent(i);
        handle_intent(i);
    }
}
