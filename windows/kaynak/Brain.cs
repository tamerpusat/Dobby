using System;
using System.Collections.Generic;

namespace Dobby
{
    public enum Posture { Stand, Sit, Loaf, Sleep, Home }

    /// <summary>One movement in the plan: which clip, how often, and how Dobby is placed afterwards.</summary>
    public sealed class Step
    {
        public string Clip; public bool Reverse; public int Loops = 1; public Posture After; public double? WalkTo; public Action Done; public bool FacePointer, Jump;
    }

    /// <summary>What a clip needs to be played. The sprite store knows it, the brain only asks.</summary>
    public interface IClipInfo { int Frames(string clip); double Fps(string clip); bool Ready(string clip, int direction); }

    /// <summary>Decides what Dobby does next. No window, no picture: only time, place and mood.</summary>
    public sealed class Brain
    {
        const double WalkUnitsPerSecond = 194;   // at the size of the sprites: this keeps his paws from sliding
        const double Gravity = 2600;
        readonly IClipInfo clips; readonly Random dice; readonly Queue<Step> plan = new Queue<Step>();
        Step now; double time; int loop; double vy, rest, jumpFrom, jumpTo, jumpHeight; bool crouched, flying, lastReverse;

        public double X, Y, Left, Right, Ground, Scale = .58, HouseDoorX;
        public int Direction = 1; public Posture Posture = Posture.Stand;
        public bool Held, HouseVisible = true, Falling, CanDrape = true;
        public string Clip = "stand"; public int Frame; public double? CursorX, CursorY;
        public Func<int> Hour = () => DateTime.Now.Hour;
        public event Action Changed;

        public Brain(IClipInfo info, int seed) { clips = info; dice = new Random(seed); }
        public bool AtHome { get { return Posture == Posture.Home; } }
        bool Inside { get { return now != null ? now.After == Posture.Home : AtHome; } }   // on his way in counts, on his way out does not
        bool Night { get { int h = Hour(); return h >= 23 || h < 7; } }

        // ---- what people do with him ----
        public void Pet()
        {
            if (Inside) { Restart(null); RiseAtHome(); Add("hpeek", 2, Posture.Home); return; }
            if (Posture == Posture.Sleep) { Restart(null); GoTo(Posture.Loaf); Add("loaf", 1, Posture.Loaf); return; }
            Restart(null); GoTo(Posture.Sit); Add("happy", 1, Posture.Sit); Add("sit", 1, Posture.Sit);
        }
        public void Treat() { LeaveHome(); GoTo(Posture.Sit); Add("treat", 9, Posture.Sit); Add("happy", 1, Posture.Sit); }
        public void GoSleep() { bool home = Inside; Restart(null); if (home) { RiseAtHome(); SleepAtHome(); return; } GoTo(Posture.Sleep); Add("sleep", 14, Posture.Sleep); }
        public void Wake() { LeaveHome(); GoTo(Posture.Stand); Add("stretch", 1, Posture.Stand); }
        public void GoHome() { if (Inside || !HouseVisible) return; Restart(null); GoTo(Posture.Stand); WalkTo(HouseDoorX); plan.Enqueue(new Step { Clip = "hin", After = Posture.Home, Done = () => Posture = Posture.Home }); SleepAtHome(); }
        public void ComeOut() { if (Inside) LeaveHome(); else if (plan.Count > 0) Restart(null); }
        /// <summary>Hunts the pointer: creeps near, crouches, leaps.</summary>
        public void Attack() { LeaveHome(); if (CursorX.HasValue) Hunt(); }
        bool PreyNear { get { return CursorX.HasValue && CursorY.HasValue && Math.Abs(CursorX.Value - X) < 760 * Scale && Ground - CursorY.Value < 560 * Scale && CursorY.Value < Ground + 30 && CursorX.Value > Left && CursorX.Value < Right; } }
        void Hunt()
        {
            double far = CursorX.Value - X, reach = 330 * Scale; GoTo(Posture.Stand); if (Math.Abs(far) > reach + 60 * Scale) WalkTo(CursorX.Value - (far < 0 ? -reach : reach));
            plan.Enqueue(new Step { Clip = "crouch", After = Posture.Stand, FacePointer = true }); Add("stalk", 1 + dice.Next(2), Posture.Stand); plan.Enqueue(new Step { Clip = "leap", After = Posture.Stand, Jump = true }); Add("land", 1, Posture.Stand); rest = 35 + dice.Next(50);
        }
        /// <summary>At each start: he comes out of his house, walks to the middle, sits down and says hello.</summary>
        public void Greet()
        {
            plan.Clear(); now = null; Y = Ground;
            if (HouseVisible) { Posture = Posture.Home; X = HouseDoorX; Show("house", 0); Add("hpeek", 1, Posture.Home); LeaveHome(false); } else { Posture = Posture.Stand; X = Left; }
            WalkTo((Left + Right) / 2); GoTo(Posture.Sit); Add("sit", 1, Posture.Sit); Add("happy", 2, Posture.Sit); Add("sit", 2, Posture.Sit);
        }
        public void PickUp() { if (Inside) return; Held = true; Falling = crouched = flying = false; plan.Clear(); now = null; Play("held"); }
        public void Drop() { if (!Held) return; Held = false; Falling = true; vy = 0; }

        /// <summary>He does not jump from pose to pose at home either: he lowers his head, rolls over, or goes in and turns; and the same backwards when he gets up.</summary>
        static string Between(string way) { return way == "hchin" ? "hcene" : way == "harm" ? "hyan" : way == "hside" ? "hdon" : null; }
        void RiseAtHome() { string c = now != null ? now.Clip : Clip, b = Between(c); if (b == null && !(now != null ? now.Reverse : lastReverse) && (c == "hcene" || c == "hyan" || c == "hdon")) b = c; if (b != null) Add(b, 1, Posture.Home, true); }
        void SleepAtHome()
        {
            string[] ways = { "harm", "hchin", "hside" };
            plan.Enqueue(new Step { Clip = "hpeek", Loops = 2, After = Posture.Home });
            for (int i = 0, n = 2 + dice.Next(3); i < n; i++) { string w = ways[dice.Next(ways.Length)]; Add(Between(w), 1, Posture.Home); Add(w, (Night ? 14 : 6) + dice.Next(8), Posture.Home); Add(Between(w), 1, Posture.Home, true); Add("hpeek", 1 + dice.Next(2), Posture.Home); }
        }
        void LeaveHome(bool atOnce = true)
        {
            if (atOnce) { bool home = Inside; Restart(null); if (!home) return; RiseAtHome(); }
            plan.Enqueue(new Step { Clip = "hin", Reverse = true, After = Posture.Stand, Done = () => { X = HouseDoorX; Y = Ground; Direction = X > (Left + Right) / 2 ? -1 : 1; } });
            Add("stand", 1, Posture.Stand);
        }
        void Restart(Step first) { plan.Clear(); if (now != null && now.WalkTo.HasValue) { now = null; Posture = Posture.Stand; } else if (now != null && (now.Loops > 1 || now.Clip == "stalk")) now = null; if (crouched) Add("crouch", 1, Posture.Stand, true); else if (flying) Add("land", 1, Posture.Stand); if (first != null) { now = null; plan.Enqueue(first); } }

        // ---- the plan ----
        void Add(string clip, int loops, Posture after, bool reverse = false) { plan.Enqueue(new Step { Clip = clip, Loops = loops, After = after, Reverse = reverse }); }
        Posture Last() { Posture p = now != null ? now.After : Posture; foreach (var s in plan) p = s.After; return p; }
        /// <summary>He never jumps from standing to sleeping: each way goes over sitting and lying.</summary>
        void GoTo(Posture target)
        {
            Posture p = Last(); if (p == Posture.Home) return;
            while (p < target) { if (p == Posture.Stand) Add("sitdown", 1, Posture.Sit); else if (p == Posture.Sit) Add("liedown", 1, Posture.Loaf); else Add("doze", 1, Posture.Sleep); p++; }
            while (p > target) { if (p == Posture.Sleep) Add("doze", 1, Posture.Loaf, true); else if (p == Posture.Loaf) Add("liedown", 1, Posture.Sit, true); else Add("sitdown", 1, Posture.Stand, true); p--; }
        }
        void WalkTo(double x) { plan.Enqueue(new Step { Clip = "walk", Loops = int.MaxValue, After = Posture.Stand, WalkTo = Math.Max(Left, Math.Min(Right, x)) }); }

        void Decide()
        {
            int d = dice.Next(100); bool tired = Night; if (rest <= 0 && PreyNear && (Posture == Posture.Stand || Posture == Posture.Sit) && dice.Next(100) < 45) { Hunt(); return; }
            switch (Posture)
            {
                case Posture.Home: LeaveHome(); break;
                case Posture.Stand:
                    if (HouseVisible && d < (tired ? 45 : 12)) GoHome();
                    else if (d < 60) { double m = 130 * Scale, x = Left + m + dice.NextDouble() * Math.Max(1, Right - Left - 2 * m); WalkTo(x); }
                    else if (d < 70) Add("stretch", 1, Posture.Stand);
                    else GoTo(Posture.Sit);
                    break;
                case Posture.Sit:
                    if (d < 34) Add("sit", 1 + dice.Next(3), Posture.Sit); else if (d < 44) Add("yawn", 1, Posture.Sit); else if (d < 58) Add("lick", 1 + dice.Next(2), Posture.Sit);
                    else if (d < (tired ? 86 : 74)) GoTo(Posture.Loaf); else GoTo(Posture.Stand);
                    break;
                case Posture.Loaf:
                    if (CanDrape && d < 28) Add("drape", 3 + dice.Next(4), Posture.Loaf); else if (d < 50) Add("loaf", 2 + dice.Next(3), Posture.Loaf);
                    else if (d < (tired ? 88 : 72)) { GoTo(Posture.Sleep); Add("sleep", (tired ? 16 : 7) + dice.Next(8), Posture.Sleep); } else GoTo(Posture.Sit);
                    break;
                case Posture.Sleep: GoTo(Posture.Loaf); Add("loaf", 1, Posture.Loaf); break;
            }
        }

        // ---- time ----
        public void Tick(double dt)
        {
            if (Held) { Advance(dt, "held", false, true); return; }
            if (Falling)
            {
                vy += Gravity * Scale * dt; Y += vy * dt; Advance(dt, "held", false, true);
                if (Y >= Ground) { Y = Ground; Falling = false; Posture = Posture.Stand; now = null; plan.Clear(); Add("stand", 1, Posture.Stand); }
                return;
            }
            if (rest > 0) rest -= dt;
            if (!AtHome) { Y = Ground; X = Math.Max(Left, Math.Min(Right, X)); }
            if (now == null)
            {
                if (plan.Count == 0) Decide(); if (plan.Count == 0) return;
                Step next = plan.Peek(); int want = next.WalkTo.HasValue ? (next.WalkTo.Value < X ? -1 : 1) : next.FacePointer && CursorX.HasValue && Math.Abs(CursorX.Value - X) > 30 * Scale ? (CursorX.Value < X ? -1 : 1) : Direction;
                if (next.WalkTo.HasValue && Math.Abs(next.WalkTo.Value - X) < 6) { plan.Dequeue(); return; }
                if (want != Direction) { if (!clips.Ready("turn", 1) || !clips.Ready(next.Clip, want)) return; now = new Step { Clip = "turn", Reverse = want > 0, After = Posture.Stand, Done = () => Direction = want }; }
                else { if (!clips.Ready(next.Clip, Direction)) return; now = plan.Dequeue(); }
                time = 0; loop = 0; if (now.Clip == "crouch") crouched = !now.Reverse; else if (now.Clip == "leap") { crouched = false; flying = true; } else if (now.Clip == "land") flying = false;
                if (now.Jump)
                {   // his paws should land on the pointer
                    double goal = CursorX.HasValue ? CursorX.Value - Direction * 130 * Scale : X + Direction * 200 * Scale, max = 460 * Scale; jumpFrom = X; jumpTo = Math.Max(Left, Math.Min(Right, Math.Max(X - max, Math.Min(X + max, goal)))); if ((jumpTo - X) * Direction < 0) jumpTo = X;
                    jumpHeight = Math.Max(45 * Scale, Math.Min(340 * Scale, CursorY.HasValue ? Ground - CursorY.Value - 165 * Scale : 0));
                }
            }
            if (now.WalkTo.HasValue)
            {
                double s = WalkUnitsPerSecond * Scale * dt, left = now.WalkTo.Value - X; if (Math.Abs(left) <= s) { X = now.WalkTo.Value; Finish(); return; }
                X += Math.Sign(left) * s; Advance(dt, "walk", false, true); if (Changed != null) Changed(); return;
            }
            if (now.Clip == "sit" && CursorX.HasValue && Math.Abs(CursorX.Value - X) < 420 * Scale + 120 && CursorY.HasValue && CursorY.Value > Y - 620 * Scale - 160 && clips.Ready("watch", Direction))
            {   // someone is near: he follows the pointer with his eyes
                double u = (CursorX.Value - X) / (300 * Scale + 80) * .5 + .5; if (Direction < 0) u = 1 - u; int f = (int)Math.Round(Math.Max(0, Math.Min(1, u)) * (clips.Frames("watch") - 1)); int cur = Clip == "watch" ? Frame : f; Show("watch", cur + Math.Sign(f - cur)); time += dt; if (time < 3) return; Finish();
                if (rest <= 0 && PreyNear && dice.Next(100) < 60) { double ahead = (CursorX.Value - X) * Direction; plan.Clear(); if (ahead > 0 && ahead < 250 * Scale && Ground - CursorY.Value < 330 * Scale) { Add("swat", 1 + dice.Next(2), Posture.Sit); rest = 12; } else Hunt(); }
                return;
            }
            if (now.Jump && Clip == "leap") { double u = Math.Max(0, Math.Min(1, (time * clips.Fps("leap") / clips.Frames("leap") - .20) / .66)); X = jumpFrom + (jumpTo - jumpFrom) * u; Y = Ground - jumpHeight * 4 * u * (1 - u); if (Changed != null) Changed(); }
            if (Advance(dt, now.Clip, now.Reverse, false) && ++loop >= now.Loops) Finish();
        }
        void Finish() { Step s = now; lastReverse = s.Reverse; now = null; Posture = s.After; if (s.Jump) { X = jumpTo; Y = Ground; } if (s.Done != null) s.Done(); }
        bool Advance(double dt, string clip, bool reverse, bool forever)
        {
            if (Clip != clip && !clips.Ready(clip, Direction)) return false; if (forever && Clip != clip) time = 0;
            int n = clips.Frames(clip); time += dt; int f = (int)(time * clips.Fps(clip)); bool end = f >= n; if (end) { time -= n / clips.Fps(clip); if (time < 0) time = 0; f = f % n; if (!forever && loop + 1 >= now.Loops) f = n - 1; }
            Show(clip, reverse ? n - 1 - f : f); return end;
        }
        void Play(string clip) { time = 0; Show(clip, 0); }
        void Show(string clip, int frame) { if (Clip == clip && Frame == frame) return; Clip = clip; Frame = frame; if (Changed != null) Changed(); }
        public string PlanText { get { var p = new List<string>(); if (now != null) p.Add(now.Clip); foreach (var s in plan) p.Add(s.Clip); return string.Join(" > ", p.ToArray()); } }
    }
}
