package com.bithack.principia.shared;

import com.bithack.principia.PrincipiaActivity;
import com.bithack.principia.R;

import com.bithack.principia.PrincipiaBackend;

import android.app.AlertDialog;
import android.app.Dialog;
import android.content.DialogInterface;
import android.os.Bundle;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup.LayoutParams;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;

public class ScriptDialog {
    static Dialog _dialog;

    static View view;
    static EditText code;
    static Button save;
    static Button cancel;
    static CustomLinearLayout ll_code;
    static LinearLayout ll_end;

    public static Dialog get_dialog() {
        if (_dialog != null)
            return _dialog;

        view = LayoutInflater.from(PrincipiaActivity.mSingleton).inflate(R.layout.script, null);
        _dialog = new Dialog(PrincipiaActivity.getContext(), android.R.style.Theme_NoTitleBar_Fullscreen) {
            @Override
            protected void onCreate(Bundle saved_instance) {
                super.onCreate(saved_instance);
                getWindow().setLayout(LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT);
            }
        };
        _dialog.setContentView(view);

        ll_code = view.findViewById(R.id.ll_code);
        ll_code.set_listener(new_state -> {
            if (new_state == CustomLinearLayout.KEYBOARD_HIDDEN)
                ll_end.setVisibility(View.VISIBLE);
            else if (new_state == CustomLinearLayout.KEYBOARD_SHOWN)
                ll_end.setVisibility(View.GONE);
        });
        ll_end = view.findViewById(R.id.ll_end);
        code = view.findViewById(R.id.script_code);
        code.setHorizontallyScrolling(true);
        int ime_options = code.getImeOptions();
        save = view.findViewById(R.id.script_save);
        ime_options |= 0x80000000; // force ascii
        code.setImeOptions(ime_options);
        cancel = view.findViewById(R.id.script_cancel);

        save.setOnClickListener(v -> {
            save();
            _dialog.dismiss();
        });
        cancel.setOnClickListener(v -> new AlertDialog.Builder(v.getContext())
            .setMessage(R.string.confirm_cancel_script_dialog)
            .setPositiveButton("Yes", (dialog, which) -> _dialog.dismiss())
            .setNegativeButton("No", null)
            .show());

        return _dialog;
    }

    public static void prepare(DialogInterface di) {
        code.setText(PrincipiaBackend.getLuaScript());
    }

    public static void save() {
        PrincipiaBackend.setLuaScript(code.getText().toString());
    }
}
