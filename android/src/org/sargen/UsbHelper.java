// SPDX-License-Identifier: GPL-3.0-or-later
package org.sargen;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.hardware.usb.UsbDevice;
import android.hardware.usb.UsbDeviceConnection;
import android.hardware.usb.UsbManager;
import android.os.Build;
import android.os.SystemClock;
import android.view.WindowManager;

/**
 * HackRF access through the Android USB Host API, called from C++ (JNI).
 *
 * Non-root apps cannot enumerate USB devices themselves: the device is found
 * and opened here, and its usbfs file descriptor is handed to libhackrf
 * (hackrf_open_by_fd). The connection must stay open while libhackrf uses it.
 */
public final class UsbHelper {
    public static final int NO_DEVICE = -1;
    public static final int PERMISSION_PENDING = -2;
    public static final int OPEN_FAILED = -3;

    private static final String ACTION_USB_PERMISSION = "org.sargen.USB_PERMISSION";
    private static final int HACKRF_VID = 0x1d50;
    private static final int PID_HACKRF_ONE = 0x6089;
    private static final int PID_JAWBREAKER = 0x604b;
    private static final int PID_RAD1O = 0xcc15;
    private static final long PERMISSION_RETRY_MS = 4000;

    private static UsbDeviceConnection sConnection;
    private static long sLastPermissionRequest;

    private UsbHelper() {
    }

    private static UsbManager manager(Context ctx) {
        return (UsbManager) ctx.getSystemService(Context.USB_SERVICE);
    }

    private static UsbDevice findHackRf(UsbManager m) {
        if (m == null)
            return null;
        for (UsbDevice d : m.getDeviceList().values()) {
            if (d.getVendorId() != HACKRF_VID)
                continue;
            final int pid = d.getProductId();
            if (pid == PID_HACKRF_ONE || pid == PID_JAWBREAKER || pid == PID_RAD1O)
                return d;
        }
        return null;
    }

    private static String modelName(int pid) {
        switch (pid) {
        case PID_HACKRF_ONE:
            return "HackRF One";
        case PID_JAWBREAKER:
            return "HackRF Jawbreaker";
        case PID_RAD1O:
            return "rad1o";
        default:
            return "HackRF";
        }
    }

    /** Short description of the attached HackRF, or an empty string if none. */
    public static synchronized String describe(Context ctx) {
        final UsbManager m = manager(ctx);
        final UsbDevice d = findHackRf(m);
        if (d == null)
            return "";
        String s = modelName(d.getProductId());
        if (!m.hasPermission(d))
            s += " (USB permission not granted yet)";
        return s;
    }

    /**
     * Opens the HackRF. Returns its usbfs file descriptor (>= 0), or
     * NO_DEVICE, PERMISSION_PENDING (the system dialog has been shown) or
     * OPEN_FAILED.
     */
    public static synchronized int open(Context ctx) {
        final UsbManager m = manager(ctx);
        final UsbDevice d = findHackRf(m);
        if (d == null)
            return NO_DEVICE;
        if (!m.hasPermission(d)) {
            requestPermission(ctx, m, d);
            return PERMISSION_PENDING;
        }
        closeConnection();
        sConnection = m.openDevice(d);
        if (sConnection == null)
            return OPEN_FAILED;
        return sConnection.getFileDescriptor();
    }

    /** Closes the connection opened by open(); call after hackrf_close(). */
    public static synchronized void close() {
        closeConnection();
    }

    private static void closeConnection() {
        if (sConnection != null) {
            sConnection.close();
            sConnection = null;
        }
    }

    private static void requestPermission(Context ctx, UsbManager m, UsbDevice d) {
        final long now = SystemClock.elapsedRealtime();
        if (now - sLastPermissionRequest < PERMISSION_RETRY_MS)
            return; // a dialog is probably still on screen
        sLastPermissionRequest = now;
        final Intent intent = new Intent(ACTION_USB_PERMISSION);
        intent.setPackage(ctx.getPackageName()); // explicit: required for mutable intents on Android 14+
        int flags = 0;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S)
            flags |= PendingIntent.FLAG_MUTABLE; // the system adds the grant result as extras
        final PendingIntent pi = PendingIntent.getBroadcast(ctx, 0, intent, flags);
        m.requestPermission(d, pi);
    }

    /** Keeps the screen on while transmitting so Android does not suspend the app. */
    public static void setKeepScreenOn(Context ctx, final boolean on) {
        if (!(ctx instanceof Activity))
            return;
        final Activity activity = (Activity) ctx;
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (on)
                    activity.getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                else
                    activity.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            }
        });
    }
}
