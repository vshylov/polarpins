// The part of tools/site_widths.py that runs in the browser. It belongs to the page that the
// check serves beside the built site, never to the site itself, whose only script is its clock.
//
// It opens every page in a frame as wide as each window, finds the texts that a reader sees and
// the pictures that have to be seen whole, and writes what is wrong with them into its own page,
// which the browser then prints.
//
// It is a module: the page says so where it loads it, and that is why it may wait at its end.

const PLAN = JSON.parse(document.getElementById("plan").textContent);

// Names in a list of fonts that say what kind of font to take, not which one.
const KINDS_OF_FONT = new Set([
    "serif", "sans-serif", "monospace", "cursive", "fantasy", "system-ui", "ui-serif",
    "ui-sans-serif", "ui-monospace", "ui-rounded", "emoji", "math", "fangsong",
]);

// The beginning of a text, to name it in a line of the report.
function shorten(text) {
    const words = text.trim().replace(/\s+/g, " ");
    return words.length > 48 ? `${words.slice(0, 45)}...` : words;
}

// The letters of Chinese and Japanese: their characters and the two kinds of kana.
const UNSPACED = /[\u3040-\u30ff\u3400-\u9fff]/g;

// How many words a text has. Chinese and Japanese put no blanks between their words, so there
// two characters count as a word: a sentence of forty of them in twenty lines is as hard to
// read as an English one with a word to a line.
function wordsOf(text) {
    const spaced = text.replace(UNSPACED, " ").trim();
    const unspaced = (text.match(UNSPACED) ?? []).length;
    return (spaced ? spaced.split(/\s+/).length : 0) + Math.ceil(unspaced / 2);
}

// Whether a reader sees what an element shows. A text that is not shown at all has no
// rectangles, so this only looks for what is hidden while it keeps its place.
function seen(element, view) {
    if (view.getComputedStyle(element).visibility !== "visible") {
        return false;
    }
    for (let one = element; one; one = one.parentElement) {
        if (view.getComputedStyle(one).opacity === "0") {
            return false;
        }
    }
    return true;
}

// The element whose lines a text is a part of. A piece of a line that `position` has moved
// counts as a block of its own: it is placed by hand, and the lines around it do not make room.
function blockOf(element, view) {
    let block = element;
    while (block.parentElement) {
        const style = view.getComputedStyle(block);
        if (style.position !== "static" || !["inline", "contents"].includes(style.display)) {
            break;
        }
        block = block.parentElement;
    }
    return block;
}

// The lines of a text as far as a reader sees them: a picture box that hides what leaves it
// also hides that part of a text. Other boxes do not count: a word that its card cuts off is a
// fault, so it is measured where it is.
function cut(lines, parent, view) {
    let kept = lines;
    for (let box = parent.closest(PLAN.boxes); box; box = box.parentElement?.closest(PLAN.boxes)) {
        const style = view.getComputedStyle(box);
        const edge = box.getBoundingClientRect();
        const left = edge.left + box.clientLeft;
        const top = edge.top + box.clientTop;
        const across = style.overflowX !== "visible";
        const down = style.overflowY !== "visible";
        kept = kept.map((line) => ({
            left: across ? Math.max(line.left, left) : line.left,
            top: down ? Math.max(line.top, top) : line.top,
            right: across ? Math.min(line.right, left + box.clientWidth) : line.right,
            bottom: down ? Math.min(line.bottom, top + box.clientHeight) : line.bottom,
        }));
    }
    return kept.filter((line) => line.right > line.left && line.bottom > line.top);
}

// The texts of a page that a reader sees: what each one says, where its lines are, the block
// that they belong to, and how many words it has in how many lines. A text is a text node, so a
// link in a sentence is a text of its own. So is a picture of words, such as a caption.
function textsOf(page, fonts) {
    const view = page.defaultView;
    const range = page.createRange();
    const walker = page.createTreeWalker(page.body, NodeFilter.SHOW_TEXT);
    const texts = [];
    for (let node = walker.nextNode(); node; node = walker.nextNode()) {
        const parent = node.parentElement;
        if (!node.data.trim() || parent.closest(PLAN.parked) || !seen(parent, view)) {
            continue;
        }
        range.selectNodeContents(node);
        const all = Array.from(range.getClientRects(), ({ left, top, right, bottom }) => (
            { left, top, right, bottom }
        ));
        const lines = cut(all, parent, view);
        if (lines.length > 0) {
            texts.push({
                words: shorten(node.data),
                lines,
                block: blockOf(parent, view),
                count: wordsOf(node.data),
                rows: new Set(all.map((line) => Math.round(line.top))).size,
            });
            fonts.add(view.getComputedStyle(parent).fontFamily);
        }
    }
    for (const picture of page.querySelectorAll(PLAN.lettered)) {
        if (picture.getClientRects().length === 0 || !seen(picture, view)) {
            continue;
        }
        const { left, top, right, bottom } = picture.getBoundingClientRect();
        const lines = cut([{ left, top, right, bottom }], picture, view);
        if (lines.length > 0) {
            const count = wordsOf(picture.alt);
            texts.push({ words: shorten(picture.alt), lines, block: picture, count, rows: 1 });
        }
    }
    return texts;
}

// How much a picture loses at the side where it loses most: to a box that hides what leaves it,
// which can be any box that the picture is in, and to the window at its left, its top and its
// right. Below the window a page scrolls.
function lostOf(picture, view, width) {
    const edge = picture.getBoundingClientRect();
    let lost = Math.max(-edge.left, -edge.top, edge.right - width);
    for (let box = picture.parentElement; box; box = box.parentElement) {
        const style = view.getComputedStyle(box);
        const rim = box.getBoundingClientRect();
        const left = rim.left + box.clientLeft;
        const top = rim.top + box.clientTop;
        if (style.overflowX !== "visible") {
            lost = Math.max(lost, left - edge.left, edge.right - left - box.clientWidth);
        }
        if (style.overflowY !== "visible") {
            lost = Math.max(lost, top - edge.top, edge.bottom - top - box.clientHeight);
        }
    }
    return lost;
}

// The pictures that have to be seen whole, each in a box that is too small for it: the box hides
// a part that the picture is there to show. A picture is named by what it says to a reader who
// cannot see it.
function picturesCut(page, width) {
    const view = page.defaultView;
    const found = [];
    for (const picture of page.querySelectorAll(PLAN.whole)) {
        if (picture.getClientRects().length === 0 || !seen(picture, view)) {
            continue;
        }
        const lost = lostOf(picture, view, width);
        if (lost > PLAN.cutOff) {
            const name = shorten(picture.alt || picture.className || picture.localName);
            found.push({ kind: "cut", a: name, by: lost });
        }
    }
    return found;
}

// The largest piece that a line of one text shares with a line of another, if it is more than
// the report allows: lines may touch, and a turned text has corners that show nothing.
function shared(one, other) {
    let most = null;
    for (const a of one.lines) {
        for (const b of other.lines) {
            const wide = Math.min(a.right, b.right) - Math.max(a.left, b.left);
            const high = Math.min(a.bottom, b.bottom) - Math.max(a.top, b.top);
            const more = !most || wide * high > most[0] * most[1];
            if (wide > PLAN.shared && high > PLAN.shared && more) {
                most = [wide, high];
            }
        }
    }
    return most;
}

// What is wrong with the page in a frame, as it is once everything has arrived in its place.
function measure(frame, fonts) {
    const page = frame.contentDocument;
    // The photos of the first screen land one after another, and are measured where they stay.
    // What never ends is measured without its motion.
    for (const animation of page.getAnimations()) {
        try {
            animation.finish();
        } catch {
            animation.cancel();
        }
    }
    const found = [];
    // The width that the page has for itself: a window with a scroll bar leaves it less.
    const width = page.documentElement.clientWidth;
    const wider = page.documentElement.scrollWidth - width;
    if (wider > 0) {
        found.push({ kind: "wider", by: wider });
    }
    const texts = textsOf(page, fonts);
    if (texts.length === 0) {
        found.push({ kind: "blank", by: 0 });
    }
    for (const text of texts) {
        // Below the window a page scrolls. To the left of it and above it nothing does.
        const out = Math.max(...text.lines.map(
            (line) => Math.max(line.right - width, -line.left, -line.top),
        ));
        if (out > PLAN.outside) {
            found.push({ kind: "outside", a: text.words, by: out });
        }
        // A sentence in a column that has no room for it: it lies over nothing and leaves
        // nothing, and nobody reads a word or two in a line. A column that has most of the
        // window cannot be wider: there the letters are too large for the window, not the
        // column too narrow for the letters.
        const narrow = text.block.getBoundingClientRect().width < width * PLAN.partOfWindow;
        const few = text.rows * PLAN.wordsInLine > text.count;
        if (narrow && few && text.count >= PLAN.sentence) {
            found.push({ kind: "squeezed", a: text.words, by: text.rows });
        }
    }
    found.push(...picturesCut(page, width));
    texts.forEach((one, index) => {
        for (const other of texts.slice(index + 1)) {
            // A browser sets the lines of one block one after another. Where they are close,
            // the line height says so, and that is the same at every width.
            const by = one.block === other.block ? null : shared(one, other);
            if (by) {
                found.push({ kind: "over", a: one.words, b: other.words, by });
            }
        }
    });
    return { found };
}

// A frame of the size of a window, with a page in it that has loaded with its pictures.
function opened(address, width) {
    return new Promise((resolve, reject) => {
        const frame = document.createElement("iframe");
        frame.width = width;
        frame.height = PLAN.height;
        frame.addEventListener("load", () => {
            if (frame.contentDocument?.location.pathname === address) {
                resolve(frame);
            } else {
                reject(new Error(`${address} did not open`));
            }
        }, { once: true });
        frame.src = address;
        document.body.append(frame);
    });
}

// The fonts that the pages name first and this computer does not have. Another font stands in
// for each, with letters of another width, so the texts are not as wide as on a computer that
// has it. A font is there if a text set in it differs from the same text in what follows it.
function standIns(lists) {
    const pen = document.createElement("canvas").getContext("2d");
    const wide = (font) => {
        pen.font = `72px ${font}`;
        return pen.measureText("Polar Pins 0123").width;
    };
    const here = (name) => ["monospace", "serif"].some(
        (other) => wide(`${name}, ${other}`) !== wide(other),
    );
    const missing = new Set();
    for (const list of lists) {
        const names = list.split(",").map((name) => name.trim());
        const kind = names.findIndex((name) => KINDS_OF_FONT.has(name));
        const own = kind < 0 ? names : names.slice(0, kind);
        if (own.length > 0 && !own.some(here)) {
            missing.add(own[0].replace(/^"|"$/g, ""));
        }
    }
    return Array.from(missing);
}

async function run() {
    const results = [];
    const fonts = new Set();
    for (const { state, page, address } of PLAN.pages) {
        for (const width of PLAN.widths) {
            // A frame of its own for every width: nothing is left over from the width before.
            // One after another: with all the frames open at once, the check took half as long
            // again.
            const frame = await opened(address, width);
            results.push({ state, page, width, ...measure(frame, fonts) });
            frame.remove();
        }
    }
    // This page has no styles, so its letters are as large as the browser makes them where a
    // page says nothing: the check has asked for that size, and reads here whether it got it.
    const letters = Number.parseFloat(getComputedStyle(document.documentElement).fontSize);
    return { results, browser: navigator.userAgent, standIns: standIns(fonts), letters };
}

// Only ASCII: how the browser and the console write other letters then does not matter.
function answer(result) {
    const sheet = document.createElement("pre");
    sheet.id = "findings";
    sheet.textContent = JSON.stringify(result).replace(
        /[^\x20-\x7e]/g,
        (letter) => String.raw`\u${letter.codePointAt(0).toString(16).padStart(4, "0")}`,
    );
    document.body.append(sheet);
}

// What goes wrong on the way is an answer as well: the check then says what it was.
try {
    answer(await run());
} catch (error) {
    answer({ error: String(error?.stack ?? error) });
}
