(function (global) {
    function initLowFaderKnobs(root) {
        if (!root) return;
        const containers = root.querySelectorAll(".fader-container");

        containers.forEach(function (container) {
            const workspace = container.querySelector(".fader-workspace");
            const cap = container.querySelector(".fader-cap-3d");
            const progress = container.querySelector(".fader-neon-progress");
            const ticksL = container.querySelector(".ticks-left");
            const ticksR = container.querySelector(".ticks-right");

            const min = parseFloat(container.dataset.min);
            const max = parseFloat(container.dataset.max);
            let currentVal = parseFloat(container.dataset.value);

            const totalTicksCount = 11;
            const majorPositions = [0, 5, 10];
            const trackHeightPixels = 250;

            let isDragging = false;

            function generateLinearTicks() {
                for (let i = totalTicksCount - 1; i >= 0; i--) {
                    const isMajor = majorPositions.indexOf(i) !== -1;
                    const threshValue = min + (i * (max - min)) / (totalTicksCount - 1);

                    const tL = document.createElement("div");
                    tL.className = "tick" + (isMajor ? " major" : "");
                    tL.dataset.threshold = String(threshValue);
                    ticksL.appendChild(tL);

                    const tR = document.createElement("div");
                    tR.className = "tick" + (isMajor ? " major" : "");
                    tR.dataset.threshold = String(threshValue);
                    ticksR.appendChild(tR);
                }
            }

            function updateFaderGraphics(value) {
                const normalized = (value - min) / (max - min);
                const percent = normalized * 100;
                cap.style.bottom = percent + "%";
                progress.style.height = percent + "%";

                const allTicks = container.querySelectorAll(".tick");
                for (let t = 0; t < allTicks.length; t++) {
                    const tick = allTicks[t];
                    const threshold = parseFloat(tick.dataset.threshold);
                    if (value >= threshold - 0.001) {
                        tick.classList.add("active");
                    } else {
                        tick.classList.remove("active");
                    }
                }
            }

            function calculateNewValue(clientY) {
                const trackEl = workspace.querySelector(".fader-track-housing");
                const trackRect = trackEl.getBoundingClientRect();
                let deltaFromBottom = trackRect.bottom - clientY;
                let normalizedRatio = deltaFromBottom / trackHeightPixels;
                if (normalizedRatio < 0) normalizedRatio = 0;
                if (normalizedRatio > 1) normalizedRatio = 1;
                currentVal = min + normalizedRatio * (max - min);
                updateFaderGraphics(currentVal);
            }

            generateLinearTicks();
            updateFaderGraphics(currentVal);

            cap.addEventListener("mousedown", function (e) {
                isDragging = true;
                document.body.style.cursor = "grabbing";
                e.preventDefault();
            });

            function onMouseMove(e) {
                if (!isDragging) return;
                calculateNewValue(e.clientY);
            }

            function onMouseUp() {
                if (!isDragging) return;
                isDragging = false;
                document.body.style.cursor = "";
            }

            cap.addEventListener(
                "touchstart",
                function (e) {
                    isDragging = true;
                    e.preventDefault();
                },
                { passive: false }
            );

            function onTouchMove(e) {
                if (!isDragging) return;
                calculateNewValue(e.touches[0].clientY);
            }

            function onTouchEnd() {
                isDragging = false;
            }

            window.addEventListener("mousemove", onMouseMove);
            window.addEventListener("mouseup", onMouseUp);
            window.addEventListener("touchmove", onTouchMove, { passive: false });
            window.addEventListener("touchend", onTouchEnd);
        });
    }

    global.initLowFaderKnobs = initLowFaderKnobs;
})(typeof window !== "undefined" ? window : this);
