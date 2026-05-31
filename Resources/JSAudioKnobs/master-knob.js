(function (global) {
    function initMasterKnobs(root) {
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

            const minAngle = -135;
            const maxAngle = 135;
            const totalAngle = maxAngle - minAngle;
            const pathLength = valuePath.getTotalLength();
            valuePath.style.strokeDasharray = String(pathLength);

            let isDragging = false;
            let startY = 0;
            let startVal = 0;

            function updateVisuals(value) {
                const normalized = (value - minVal) / (maxVal - minVal);
                const angle = minAngle + normalized * totalAngle;
                dial.style.transform = "rotate(" + angle + "deg)";
                dotPivot.style.transform = "rotate(" + angle + "deg)";
                const dashOffset = pathLength - normalized * pathLength;
                valuePath.style.strokeDashoffset = String(dashOffset);
                dot.style.opacity = normalized <= 0.005 ? 0 : 1;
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

    global.initMasterKnobs = initMasterKnobs;
})(typeof window !== "undefined" ? window : this);
