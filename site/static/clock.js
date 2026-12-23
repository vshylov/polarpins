// The clock of the taskbar that the pages draw: it shows the time and the date of the visitor's
// computer, written as the language of their browser writes them. It is the only script of the
// site, and it sends nothing: the policy of the site allows no connection at all.
//
// A page that is shown without it keeps the time that its template has.

(() => {
    "use strict";

    const clocks = document.querySelectorAll(".clock");
    if (clocks.length === 0) {
        return;
    }

    // The first language of the list that the browser can write dates in is taken. A page is not
    // told the regional format of Windows, and this list is the closest to it: it names the
    // country, as in "en-GB", where the language of the browser's own menus may not. The year has
    // four digits, as the taskbar of Windows shows it.
    const languages = navigator.languages;
    const time = new Intl.DateTimeFormat(languages, { hour: "numeric", minute: "2-digit" });
    const date = new Intl.DateTimeFormat(languages, {
        year: "numeric", month: "numeric", day: "numeric",
    });

    // The two lines are one text, which the style sheet breaks where this does.
    function show() {
        const now = new Date();
        const text = `${time.format(now)}\n${date.format(now)}`;
        for (const clock of clocks) {
            clock.textContent = text;
        }
    }

    // Once at the beginning of every minute. A timer that comes a moment early shows the old
    // minute again, and waits for that moment.
    function tick() {
        show();
        setTimeout(tick, 60000 - Date.now() % 60000);
    }

    tick();
    // A browser lets the timers of a page wait while nobody sees it: in a tab in the background,
    // or among the pages that it keeps to go back to.
    document.addEventListener("visibilitychange", show);
    window.addEventListener("pageshow", show);
})();
