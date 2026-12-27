package com.bithack.principia;

import android.content.Context;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;

/**
 * Custom EditText class that will automatically show the keyboard when it gains focus.
 */
public class CustomEditText extends EditText {
    private boolean _show_keyboard = false;

    public CustomEditText(Context context) {
        super(context);
    }

    @Override
    public void onWindowFocusChanged(boolean hasWindowFocus) {
        super.onWindowFocusChanged(hasWindowFocus);
        show_keyboard();
    }

    public void request_focus() {
        requestFocus();
        _show_keyboard = true;
        show_keyboard();
    }

    private void show_keyboard() {
        if (hasWindowFocus() && _show_keyboard) {
            if (isFocused()) {
                CustomEditText cet = this;
                post(() -> {
                    final InputMethodManager imm = (InputMethodManager)
                        getContext().getSystemService(Context.INPUT_METHOD_SERVICE);
                    imm.showSoftInput(cet, 0);
                });
            }
            _show_keyboard = false;
        }
    }
}
