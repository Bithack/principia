package com.bithack.principia;

import com.bithack.principia.shared.LoginDialog;
import com.bithack.principia.shared.RegisterDialog;
import com.bithack.principia.shared.ScriptDialog;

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

    static Toast last_toast = null;

    public static final int LEVEL_LOCAL   = 0;
    public static final int LEVEL_DB      = 1;
    public static final int LEVEL_MAIN    = 2;

    public static final int ACTION_HIGHLIGHT_SELECTED = 28;
    public static final int ACTION_ENTITY_MODIFIED = 38;
    public static final int ACTION_AUTOSAVE = 49;

    public static final int DIALOG_LUASCRIPT        = 141;
    public static final int DIALOG_LOGIN            = 301;
    public static final int DIALOG_REGISTER         = 303;

    public static final int CLOSE_ALL_DIALOGS            = 200;
    public static final int CLOSE_ABSOLUTELY_ALL_DIALOGS = 201;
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
        SDLActivity.mSingleton.runOnUiThread(() -> {
            if (last_toast != null)
                last_toast.setText(s);
            else
                last_toast = Toast.makeText(SDLActivity.mSingleton, s, longd==1?Toast.LENGTH_LONG:Toast.LENGTH_SHORT);

            last_toast.show();
        });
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

    private List<Dialog> open_dialogs = new ArrayList<Dialog>();

    @Override
    protected Dialog onCreateDialog(int num) {
        Dialog d = null;

        switch (num) {
        case DIALOG_LUASCRIPT:          d = ScriptDialog.get_dialog(); break;
        case DIALOG_LOGIN:              d = LoginDialog.get_dialog(); break;
        case DIALOG_REGISTER:           d = RegisterDialog.get_dialog(); break;

        case CLOSE_ALL_DIALOGS:         break; /* do nothing */
        case CLOSE_ABSOLUTELY_ALL_DIALOGS:
            SDLActivity.mSingleton.runOnUiThread(() -> {
                Log.v("Principia", "Closing all dialogs.");

                for (Dialog open_dialog : open_dialogs) {
                    Log.v("Principia", "Closing a dialog["+open_dialog.toString()+"]");
                    //open_dialog.dismiss();
                }
                open_dialogs.clear();
            });
            break;

        case CLOSE_REGISTER_DIALOG:
            SDLActivity.mSingleton.runOnUiThread(() -> RegisterDialog.get_dialog().dismiss());
            break;

        case DISABLE_REGISTER_LOADER:
            SDLActivity.mSingleton.runOnUiThread(() -> RegisterDialog.progressbar.setVisibility(View.GONE));
            break;

        default: Log.e("Principia", "Unhandled UI Dialog: "+num); break;
        }

        if (d != null) {
            Log.v("Principia", "Adding dialog: "+ d);
            //this.open_dialogs.add(d);
            if (d.getWindow() != null) {
                d.getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,WindowManager.LayoutParams.FLAG_FULLSCREEN);
            }
        }

        return d;
    }

    @Override
    public void onPrepareDialog(int d, Dialog dialog, Bundle bundle) {
        switch (d) {
            case DIALOG_LUASCRIPT:          ScriptDialog.prepare(dialog); break;
            case DIALOG_LOGIN:              LoginDialog.prepare(dialog); break;
        }

        /* Dialogs that need a separate onShowListener */
        switch (d) {
            case DIALOG_LOGIN:
            case DIALOG_REGISTER:
                break;

            default: dialog.setOnShowListener(this); break;
        }

        /* Dialogs that need to dismiss HARD */
        switch (d) {
            default: dialog.setOnDismissListener(this); break;
        }

        //dialog.setOnCancelListener(this);
    }

    public void onDismiss(DialogInterface dialog) {
        Log.v("Principia", "dialog onDismiss called");
        open_dialogs.remove(dialog);
        num_dialogs --;
        if (num_dialogs <= 0){
            num_dialogs = 0;
            PrincipiaBackend.focusGL(true);
        }
    }

    public void onShow(DialogInterface dialog) {
        Log.v("Principia", "dialog onShow called");
        this.open_dialogs.add((Dialog) dialog);
        num_dialogs  ++;
        if (num_dialogs == 1) {
            PrincipiaBackend.focusGL(false);
        }
    }

    public static void on_show(DialogInterface dialog) {
        Log.v("Principia", "dialog onShow called");
        num_dialogs ++;
        if (num_dialogs == 1) {
            PrincipiaBackend.focusGL(false);
        }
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
