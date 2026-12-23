// How finely a phone draws, and how often. Few phones tell what the graphics chip needed for a picture, and all of them slow down when they get warm. What there is
// on every phone: the time from one picture to the next, and what the processor did of it. So this remembers what was too much and does not try it again every few
// seconds: a stutter that keeps coming back is worse than a picture that is a little softer. Tried on made-up phones: tools/phone/phone.sh govern
struct Governor {
  float scale = .8f;   // share of the lines that is drawn
  bool lite = false;   // the last resort of the renderer
  int every = 1;       // beats of the screen a picture stays
  int least = 1;       // and no fewer than these: more than 60 pictures a second only warm the hand
  float rest = 2500;   // the first seconds in a street tell nothing: everything is used for the first time
  // the rest is its own business
  float roof = 9, slow = 0, quick = 0, mean = 0, work = 0, wait = 0, pause = 60000;  // times in milliseconds; roof: this fine was too much
  void change() { slow = quick = 0, mean = 0, rest = std::max(rest, 600.f); }
  void step(float ms, float cpu, float beat) {
    if (ms > 350) {  // a pause, or something was loaded
      slow = quick = 0, rest = std::max(rest, 500.f);
      return;
    }
    wait -= ms;
    if ((rest -= ms) > 0) return;
    const float goal = beat * every;
    mean = mean == 0 ? ms : lerp(mean, ms, .06f);
    work = work == 0 ? cpu : lerp(work, cpu, .06f);
    const bool late = ms > goal * 1.35f;
    slow = late ? slow + ms : std::max(0.f, slow - ms * .4f);
    quick = late ? std::max(0.f, quick - ms * 25) : quick + ms;
    if (slow > 260) {
      const bool busy = work > goal * .88f;  // the processor is the one that is late: fewer lines would not help it
      if (!busy && scale > .56f) {
        roof = scale;
        scale = std::max(.55f, scale * clampf(sqrtf(goal / std::max(mean, 1.f)), .80f, .92f));
        if (wait <= 0) wait = pause;
      } else if (!lite)
        lite = true;
      else if (goal < 30) {  // an even 30 is better than an uneven 45
        while (beat * every < 30) every++;
        roof = 9, wait = 0;
        scale = std::max(scale, .7f);
      } else if (scale > .56f)
        scale = std::max(.55f, scale * .9f);
      change();
    } else if (quick > 5000) {
      const float up = std::min(1.f, scale * 1.07f);
      if (scale < 1 && (up < roof * .90f || wait <= 0)) {  // a crowded crossing needs a tenth more than the street before it
        if (up >= roof * .90f) roof = up / .89f, wait = pause = std::min(600000.f, pause * 2);  // once in a while it may have become easier: one step
        scale = up;
        change();
      } else if (scale >= 1 && wait <= 0 && work < goal * .4f && (lite || every > least)) {
        if (lite)
          lite = false;
        else
          every = least;
        wait = pause = std::min(600000.f, pause * 2);
        change();
      } else
        quick = 5000;
    }
  }
};
