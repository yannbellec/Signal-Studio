(function (global) {
    function initUi1Knobs(root) {
        if (!root) return;
        const knobs = root.querySelectorAll(".knob-container");

        knobs.forEach(function (knob) {
            const dial = knob.querySelector(".knob-dial");
            const dotPivot = knob.querySelector(".knob-dot-pivot");
            const dot = knob.querySelector(".knob-dot");
            const valuePath = knob.querySelector(".value");

            const minVal = parseFloat(knob.dataset.min);
            const maxVal = parseFloat(knob.dataset.max);
            let currentVal = parseFloat(knob.dataset.value);
            const isBipolar = knob.classList.contains("bipolar");

            const minAngle = -135;
            const maxAngle = 135;
            const totalAngle = maxAngle - minAngle;
            const pathLength = valuePath.getTotalLength();

            let isDragging = false;
            let startY = 0;
            let startVal = 0;

            function updateVisuals(value) {
                const normalized = (value - minVal) / (maxVal - minVal);
                const angle = minAngle + normalized * totalAngle;
                dial.style.transform = "rotate(" + angle + "deg)";
                dotPivot.style.transform = "rotate(" + angle + "deg)";

                if (isBipolar) {
                    if (normalized >= 0.5) {
                        const dashLength = (normalized - 0.5) * pathLength;
                        const startGap = 0.5 * pathLength;
                        valuePath.style.strokeDasharray =
                            "0 " + startGap + " " + dashLength + " " + pathLength;
                    } else {
                        const dashLength = (0.5 - normalized) * pathLength;
                        const startGap = normalized * pathLength;
                        valuePath.style.strokeDasharray =
                            "0 " + startGap + " " + dashLength + " " + pathLength;
                    }
                } else {
                    const dashLength = normalized * pathLength;
                    valuePath.style.strokeDasharray = dashLength + " " + pathLength;
                }

                if (normalized <= 0.001 && !isBipolar) {
                    dot.style.opacity = 0;
                } else if (isBipolar && Math.abs(normalized - 0.5) <= 0.01) {
                    dot.style.opacity = 0;
                } else {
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
                const valueChange = (deltaY / 130) * range;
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

    global.initUi1Knobs = initUi1Knobs;
})(typeof window !== "undefined" ? window : this);
