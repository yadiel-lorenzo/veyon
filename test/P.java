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
  static Map<String, Object> demo(String token) { Map<String, Object> m = new TreeMap<String, Object>(); m.put("0", token.getBytes()); m.put("3", "127.0.0.1"); m.put("4", 11999); return m; }
  static final Map<String, Object> N = Features.NO_ARGUMENTS;
  static List<F> l = new ArrayList<F>();
  static String names(Set<UUID> s) { TreeSet<String> r = new TreeSet<String>(); for (F f : l) if (s.contains(f.state)) r.add(f.n); return r.toString().replace(" ", ""); }
  static void step(String s) { log("STEP " + System.currentTimeMillis() + " " + s); }
  public static void main(String[] a) throws Exception {
    Map<String, Object> all = Features.arguments(0, new Wire.Strings());
    l.add(new F("lock", Features.LOCK, 0, N, 1, N, Features.LOCK)); l.add(new F("demoF", Features.DEMO_FULL_SCREEN, 2, demo("t1"), 3, N, Features.DEMO_FULL_SCREEN)); l.add(new F("demoW", Features.DEMO_WINDOW, 2, demo("t2"), 3, N, Features.DEMO_WINDOW));
    l.add(new F("noNet", Features.INTERNET, 0, N, 1, N, Features.INTERNET_BLOCKED)); l.add(new F("appr", Features.WEB_CONTROL, 0, Features.arguments(1, Features.websites("canva.com")), 0, all, Features.WEB_APPROVED)); l.add(new F("restr", Features.WEB_CONTROL, 0, Features.arguments(2, Features.websites("canva.com")), 0, all, Features.WEB_RESTRICTED));
    l.add(new F("exam", Features.EXAM, 0, Features.arguments("https://example.com", 1), 1, N, Features.EXAM));
    l.add(new F("cam", Features.CAMERA, 0, N, 1, N, Features.CAMERA_BLOCKED)); l.add(new F("print", Features.PRINTING, 0, N, 1, N, Features.PRINTING_BLOCKED)); l.add(new F("mute", Features.SOUND, 0, N, 1, N, Features.SOUND_MUTED));
    T m = teacher("Master", a), p = teacher("App", a); Thread.sleep(6000); int w = Integer.parseInt(a[3]); log("RESULT start " + names(m.active));
    int k = a.length > 4 ? Integer.parseInt(a[4]) : 7;
    if (k > 3) for (F x : l) { step(x.n + " on"); m.c.send(x.f, x.on, x.a); Thread.sleep(w + 1500); String s = names(p.active); step(x.n + " off"); p.c.send(x.f, x.off, x.b); Thread.sleep(w + 1500); log("RESULT " + x.n + ": on " + s + " off by the other " + names(m.active)); }
    for (F x : l.subList(0, k)) for (F y : l.subList(0, k)) if (x != y) {
      m.c.send(x.f, x.on, x.a); Thread.sleep(w); step(x.n + "," + y.n); p.c.send(y.f, y.on, y.a); Thread.sleep(w + 1500); String s = names(m.active), s2 = names(p.active);
      step("- " + y.n); m.c.send(y.f, y.off, y.b); Thread.sleep(w); String r = names(p.active); step("- " + x.n); p.c.send(x.f, x.off, x.b); Thread.sleep(w); String e = names(m.active);
      log("RESULT " + x.n + "," + y.n + " " + s + (s.equals(s2) ? "" : "DIFFERENT" + s2) + " -" + y.n + " " + r + " -" + x.n + " " + e); }
    // the lock ends before the demo
    F x = l.get(0), y = l.get(2);
    m.c.send(x.f, x.on, x.a); Thread.sleep(w); step("lock,demoW"); p.c.send(y.f, y.on, y.a); Thread.sleep(6000); step("- lock"); m.c.send(x.f, x.off, x.b); Thread.sleep(3000); step("lock again"); m.c.send(x.f, x.on, x.a); Thread.sleep(3000);
    step("- lock again"); m.c.send(x.f, x.off, x.b); Thread.sleep(3000); step("- demoW"); p.c.send(y.f, y.off, y.b); Thread.sleep(3000); log("RESULT end " + names(m.active));
    // an exam goes on without a teacher, and it does not accept anything that interrupts it
    F net = l.get(3), sites = l.get(4), exam = l.get(6);
    m.c.send(sites.f, sites.on, sites.a); Thread.sleep(w + 1000); m.c.send(exam.f, exam.on, exam.a); Thread.sleep(w + 5000); log("RESULT exam after approved websites " + names(p.active));
    p.c.send(Features.CLOSE_PROGRAMS, 0, N); p.c.send(Features.SIGN_OUT, 0, N); p.c.send(net.f, net.on, net.a); Thread.sleep(w + 1000); log("RESULT refused: close programs, sign out, Internet " + names(m.active));
    Map<String, Object> forced = demo("t3"); forced.put("99", true); p.c.send(y.f, y.on, forced); Thread.sleep(w + 1500); log("RESULT demo which the teacher wants " + names(m.active)); p.c.send(y.f, y.off, y.b); Thread.sleep(w);
    m.c.send(Features.TEACHER, Features.TEACHER_LEAVES, N); p.c.send(Features.TEACHER, Features.TEACHER_LEAVES, N); Thread.sleep(500); step("no teacher"); m.c.close(); p.c.close(); Thread.sleep(200000);
    m = teacher("Master", a); Thread.sleep(6000); step("teacher again"); log("RESULT exam after 200 s without a teacher " + names(m.active)); m.c.send(exam.f, exam.off, exam.b); Thread.sleep(w + 3000); log("RESULT end exam " + names(m.active));
    log("DONE"); m.c.close(); Thread.sleep(500); System.exit(0);
  }
}
