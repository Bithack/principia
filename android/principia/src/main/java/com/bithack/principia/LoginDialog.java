package com.bithack.principia;

import android.app.AlertDialog;
import android.app.Dialog;
import android.view.LayoutInflater;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;

public class LoginDialog {
    static AlertDialog _dialog;

    static View view;
    static EditText et_username;
    static EditText et_password;

    static Button btn_register_account;

    public static Dialog get_dialog() {
        if (_dialog != null)
            return _dialog;

        view = LayoutInflater.from(PrincipiaActivity.mSingleton).inflate(R.layout.login, null);

        _dialog = new AlertDialog.Builder(PrincipiaActivity.mSingleton)
                .setView(view)
                .setTitle("Log in")
                .setPositiveButton("Log in", null)
                .setNegativeButton("Cancel", (dialog, which) -> {})
                .create();

        _dialog.setOnShowListener(dialog -> {
            PrincipiaActivity.on_show(dialog);

            Button b = _dialog.getButton(AlertDialog.BUTTON_POSITIVE);

            b.setOnClickListener(v -> {
                String username = et_username.getText().toString().trim();
                String password = et_password.getText().toString().trim();

                if (username.isEmpty() || password.isEmpty()) {
                    PrincipiaActivity.message("You must enter a valid username and password.", 0);
                    return;
                }

                PrincipiaBackend.login(username, password);

                _dialog.dismiss();
            });
        });

        et_username = view.findViewById(R.id.login_username);
        et_password = view.findViewById(R.id.login_password);
        btn_register_account = view.findViewById(R.id.btn_register_account);

        btn_register_account.setOnClickListener(v -> {
            PrincipiaActivity.open_dialog(PrincipiaActivity.DIALOG_REGISTER);
            _dialog.dismiss();
        });

        return _dialog;
    }
}
