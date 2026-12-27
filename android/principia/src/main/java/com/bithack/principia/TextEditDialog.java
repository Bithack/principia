package com.bithack.principia;

import android.app.AlertDialog;
import android.text.InputType;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;

/**
 * Native Android text edit dialog for multiline Imgui text fields.
 */
public class TextEditDialog {
    private static boolean committed = false;

    private static void runUI(PrincipiaActivity activity, final String text) {
        final CustomEditText et = new CustomEditText(activity);
        et.setSingleLine(false);
        et.setGravity(Gravity.TOP | Gravity.START);
        et.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE);
        et.setText(text == null ? "" : text);
        et.setSelection(et.getText().length());

        DisplayMetrics metrics = activity.getResources().getDisplayMetrics();
        float density = metrics.density;
        int pad = (int) (12 * density);
        int box_height = (int) (metrics.heightPixels * 0.45f);

        LinearLayout row = new LinearLayout(activity);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(pad, pad, pad, pad);

        LinearLayout.LayoutParams box_params = new LinearLayout.LayoutParams(0, box_height, 1.0f);
        box_params.rightMargin = pad;
        row.addView(et, box_params);

        Button done = new Button(activity);
        done.setText("Done");
        row.addView(done, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT,
            LinearLayout.LayoutParams.WRAP_CONTENT));

        final AlertDialog dialog = new AlertDialog.Builder(activity).create();
        dialog.setView(row);
        dialog.setCancelable(true);

        dialog.setOnShowListener(activity);

        dialog.setOnDismissListener(d -> {
            if (!committed) {
                committed = true;
                PrincipiaBackend.textEditDone(null);
            }

            activity.onDismiss(d);
        });

        done.setOnClickListener(v -> {
            committed = true;
            PrincipiaBackend.textEditDone(et.getText().toString());
            dialog.dismiss();
        });

        dialog.show();
        et.request_focus();

        if (dialog.getWindow() != null)
            dialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_VISIBLE);
    }

    public static void run(final String text) {
        committed = false;
        PrincipiaActivity activity = PrincipiaActivity.mSingleton;

        activity.runOnUiThread(() -> {
            runUI(activity, text);
        });
    }
}
