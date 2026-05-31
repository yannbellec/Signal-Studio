(function (global) {
    function initPanoramaKnobs(root) {
        if (!root) return;
        const knobs = root.querySelectorAll(".knob-container");

        knobs.forEach(function (knob) {
            const dial = knob.querySelector(".knob-dial");
            const dotPivot = knob.querySelector(".knob-dot-pivot");
            const dot = knob.querySelector(".knob-dot");
            const pathLeft = knob.querySelector(".value-left");
            const pathRight = knob.querySelector(".value-right");

            const minVal = parseFloat(knob.dataset.min);
            const maxVal = parseFloat(knob.dataset.max);
            let currentVal = parseFloat(knob.dataset.value);

            const minAngle = -135;
            const maxAngle = 135;
            const totalAngle = maxAngle - minAngle;

            const lengthLeft = pathLeft.getTotalLength();
            const lengthRight = pathRight.getTotalLength();
            pathLeft.style.strokeDasharray = String(lengthLeft);
            pathRight.style.strokeDasharray = String(lengthRight);

            let isDragging = false;
            let startY = 0;
            let startVal = 0;

            function updateVisuals(value) {
                const normalized = (value - minVal) / (maxVal - minVal);
                const angle = minAngle + normalized * totalAngle;
                dial.style.transform = "rotate(" + angle + "deg)";
                dotPivot.style.transform = "rotate(" + angle + "deg)";

                if (Math.abs(normalized - 0.5) <= 0.002) {
                    pathLeft.style.strokeDashoffset = String(lengthLeft);
                    pathRight.style.strokeDashoffset = String(lengthRight);
                    dot.style.opacity = 0;
                } else if (normalized > 0.5) {
                    pathLeft.style.strokeDashoffset = String(lengthLeft);
                    const factor = (normalized - 0.5) / 0.5;
                    pathRight.style.strokeDashoffset = String(lengthRight - factor * lengthRight);
                    dot.style.opacity = 1;
                } else {
                    pathRight.style.strokeDashoffset = String(lengthRight);
                    const factor = (0.5 - normalized) / 0.5;
                    pathLeft.style.strokeDashoffset = String(lengthLeft - factor * lengthLeft);
                    dot.style.opacity = 1;
                }
            }

            updateVisuals(currentVal);

            dial.addEventListener("mousedown", function (e) {
                isDragging = true;
                startY = e.clientY;
                startVal = currentVal;
                document.body.style.cursor = "grabbing";
                e.preventDefault();
            });

            function onMouseMove(e) {
                if (!isDragging) return;
                const deltaY = startY - e.clientY;
                const range = maxVal - minVal;
                const valueChange = (deltaY / 160) * range;
                currentVal = startVal + valueChange;
                if (currentVal < minVal) currentVal = minVal;
                if (currentVal > maxVal) currentVal = maxVal;
                updateVisuals(currentVal);
            }

            function onMouseUp() {
                if (!isDragging) return;
                isDragging = false;
                document.body.style.cursor = "";
            }

            window.addEventListener("mousemove", onMouseMove);
            window.addEventListener("mouseup", onMouseUp);
        });
    }

    global.initPanoramaKnobs = initPanoramaKnobs;
})(typeof window !== "undefined" ? window : this);
