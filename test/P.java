package io.github.yadiellorenzo.veyonteacher;
import java.util.*;
/** Two teachers use every function one after another. Both have to see the same afterwards: user, password, port, waiting time */
public class P {
  static class T { Client c; volatile Set<UUID> active = new HashSet<UUID>(); }
  static T teacher(final String n, String[] a) throws Exception { final T t = new T();
    t.c = new Client("127.0.0.1", Integer.parseInt(a[2]), Login.withPassword(a[0], a[1]), 500, 1500, new Client.Listener() {
      public void onConnected(Client c) { } public void onScreen(Client c) { } public void onClosed(Client c, boolean d, String x) { log(n + " CLOSED " + d + " " + x); }
      public void onMessage(Client c, UUID f, int m, Map<String, Object> x) {
        if (f.equals(Features.ACTIVE_FEATURES)) { Set<UUID> s = new HashSet<UUID>(); for (String i : Features.list(x, "0")) try { s.add(UUID.fromString(i.replaceAll("[{}]", ""))); } catch (Exception e) { } t.active = s; }
        if (f.equals(Features.TOOLBAR)) c.send(Features.TOOLBAR, Features.TOOLBAR_SET_INFO, Features.arguments(true, n, "237", "237-01")); } });
    t.c.start(); return t; }
  static void log(String s) { System.out.println(s); System.out.flush(); }
  static class F { String n; UUID f, state; int on, off; Map<String, Object> a, b; F(String n, UUID f, int on, Map<String, Object> a, int off, Map<String, Object> b, UUID s) { this.n = n; this.f = f; this.on = on; this.a = a; this.off = off; this.b = b; state = s; } }
  static final Map<String, Object> N = Features.NO_ARGUMENTS;
  static void step(String s) { log("STEP " + System.currentTimeMillis() + " " + s); }
  public static void main(String[] a) throws Exception {
    F exam = new F("exam", Features.EXAM, 0, Features.arguments("https://example.com", 1), 1, N, Features.EXAM);
    T m = teacher("Master", a), p = teacher("App", a); Thread.sleep(6000);
    m.c.send(exam.f, exam.on, exam.a); Thread.sleep(15000); step("READY");
    while (!new java.io.File("results/next").exists()) Thread.sleep(300);
    m.c.send(exam.f, exam.off, exam.b); step("LONG"); Thread.sleep(36000);
    // the taskbar has to be back, no matter when the exam is ended
    for (int time : new int[]{700, 1500, 3000, 6000}) { p.c.send(exam.f, exam.on, exam.a); Thread.sleep(time); p.c.send(exam.f, exam.off, exam.b); step("QUICK" + time); Thread.sleep(36000); }
    log("DONE"); m.c.close(); Thread.sleep(500); System.exit(0);
  }
}
