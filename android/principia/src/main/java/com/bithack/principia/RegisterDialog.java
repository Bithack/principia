package com.bithack.principia;

import android.app.AlertDialog;
import android.app.Dialog;
import android.view.LayoutInflater;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.ProgressBar;

public class RegisterDialog {
    static AlertDialog _dialog;

    static View view;
    static EditText et_username;
    static EditText et_email;
    static EditText et_password;
    static EditText et_password_confirm;
    public static ProgressBar progressbar;

    public static Dialog get_dialog() {
        if (_dialog != null)
            return _dialog;

        view = LayoutInflater.from(PrincipiaActivity.mSingleton).inflate(R.layout.register, null);

        _dialog = new AlertDialog.Builder(PrincipiaActivity.mSingleton)
                .setView(view)
                .setTitle("Register")
                .setPositiveButton("Register", null)
                .setNegativeButton("Cancel", (dialog, which) -> {})
                .create();

        _dialog.setOnShowListener(dialog -> {
            PrincipiaActivity.on_show(dialog);

            Button b = _dialog.getButton(AlertDialog.BUTTON_POSITIVE);

            b.setOnClickListener(v -> {
                final String username = et_username.getText().toString().trim();
                final String password = et_password.getText().toString().trim();
                final String password_confirm = et_password_confirm.getText().toString().trim();
                final String email = et_email.getText().toString().trim();

                if (password.length() < 6 || password.length() > 100) {
                    PrincipiaActivity.message("Your password must be at least 3 and at most 100 characters.", 0);
                    return;
                }

                if (!password.equals(password_confirm)) {
                    PrincipiaActivity.message("The two passwords you entered don't match.", 0);
                    return;
                }

                if (username.length() < 3 || username.length() > 20) {
                    PrincipiaActivity.message("Your username must be at least 3 and at most 20 characters.", 0);
                    return;
                }

                if (!android.util.Patterns.EMAIL_ADDRESS.matcher(email).matches()) {
                    PrincipiaActivity.message("You must enter a valid email address.", 0);
                    return;
                }

                progressbar.setVisibility(View.VISIBLE);
                PrincipiaBackend.register(username, email, password);
            });
        });

        et_username = view.findViewById(R.id.register_username);
        et_email = view.findViewById(R.id.register_email);
        et_password = view.findViewById(R.id.register_password);
        et_password_confirm = view.findViewById(R.id.register_password_confirm);
        progressbar = view.findViewById(R.id.register_progress);

        return _dialog;
    }
}
