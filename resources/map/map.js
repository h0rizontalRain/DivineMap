(function () {
    "use strict";

    var bridge = null;
    var map = null;
    var markers = {};
    var cluster = null;
    var pendingMarker = null;
    var infoWindow = null;
    var viewportTimer = null;
    var mapReady = false;

    function status(message) {
        var element = document.getElementById("status");
        element.textContent = message;
        element.classList.remove("hidden");
    }

    function hideStatus() {
        document.getElementById("status").classList.add("hidden");
    }

    function notifyError(category, message) {
        status(message);
        if (bridge && bridge.mapError) {
            bridge.mapError(category, message);
        }
    }

    function installBridge(callback) {
        if (!window.qt || !window.qt.webChannelTransport) {
            notifyError("webchannel", "Qt WebChannel 未就绪。");
            return;
        }
        new QWebChannel(window.qt.webChannelTransport, function (channel) {
            bridge = channel.objects.mapBridge;
            callback();
        });
    }

    function loadScript(url, callback) {
        var script = document.createElement("script");
        script.src = url;
        script.async = true;
        script.onload = callback;
        script.onerror = function () {
            notifyError("amap-js", "高德地图脚本加载失败，请检查 JS Key、安全密钥和网络。");
        };
        document.head.appendChild(script);
    }

    function emitViewport() {
        if (!mapReady || !bridge) {
            return;
        }
        clearTimeout(viewportTimer);
        viewportTimer = setTimeout(function () {
            var bounds = map.getBounds();
            var southWest = bounds.getSouthWest();
            var northEast = bounds.getNorthEast();
            var center = map.getCenter();
            bridge.viewportChanged({
                west: southWest.lng,
                south: southWest.lat,
                east: northEast.lng,
                north: northEast.lat,
                centerLongitude: center.lng,
                centerLatitude: center.lat,
                zoom: map.getZoom()
            });
        }, 250);
    }

    function markerContent(color) {
        var element = document.createElement("div");
        element.className = "marker";
        element.style.background = color || "#1f77b4";
        return element;
    }

    function escapeHtml(value) {
        return String(value || "")
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
            .replace(/"/g, "&quot;");
    }

    function openPlaceInfo(place, position) {
        if (!infoWindow) {
            infoWindow = new AMap.InfoWindow({ offset: new AMap.Pixel(0, -12) });
        }
        infoWindow.setContent("<div><strong>" + escapeHtml(place.name) + "</strong></div>");
        infoWindow.open(map, position || [Number(place.longitude), Number(place.latitude)]);
    }

    function rebuildCluster() {
        if (cluster) {
            cluster.setMap(null);
            cluster = null;
        }
        var markerList = Object.keys(markers).map(function (key) { return markers[key]; });
        if (!markerList.length || !window.AMap.MarkerCluster) {
            return;
        }
        cluster = new AMap.MarkerCluster(map, markerList, {
            gridSize: 80,
            maxZoom: 18
        });
        cluster.on("click", function (event) {
            if (event.clusterData && event.clusterData.length > 1 && map.getZoom() < 18) {
                map.setZoomAndCenter(map.getZoom() + 2, event.lnglat);
                return;
            }
            if (event.clusterData && event.clusterData.length > 1) {
                var names = event.clusterData
                    .map(function (item) { return item.marker && item.marker.__place ? item.marker.__place.name : ""; })
                    .filter(Boolean)
                    .slice(0, 12)
                    .map(escapeHtml)
                    .join("<br>");
                if (!infoWindow) {
                    infoWindow = new AMap.InfoWindow({ offset: new AMap.Pixel(0, -12) });
                }
                infoWindow.setContent("<div><strong>聚合地点</strong><br>" + names + "</div>");
                infoWindow.open(map, event.lnglat);
            }
        });
    }

    function initializeMap(options) {
        if (!options || !options.jsApiKey || !options.jsSecurityCode) {
            status("未配置高德 JS API Key 或安全密钥。请在设置中补齐后重新加载地图。");
            return;
        }

        window._AMapSecurityConfig = {
            securityJsCode: options.jsSecurityCode
        };

        var plugins = [
            "AMap.Scale",
            "AMap.ToolBar",
            "AMap.MarkerCluster"
        ].join(",");
        var url = "https://webapi.amap.com/maps?v=2.0&key="
            + encodeURIComponent(options.jsApiKey)
            + "&plugin="
            + encodeURIComponent(plugins);

        status("正在加载高德地图...");
        loadScript(url, function () {
            try {
                var center = [116.397428, 39.90923];
                if (options.restoreLastViewport) {
                    center = [Number(options.longitude), Number(options.latitude)];
                }
                map = new AMap.Map("map", {
                    zoom: Number(options.zoom || 12),
                    center: center,
                    resizeEnable: true
                });
                map.addControl(new AMap.Scale());
                map.addControl(new AMap.ToolBar({ position: "RB" }));
                map.on("moveend", emitViewport);
                map.on("zoomend", emitViewport);
                mapReady = true;
                hideStatus();
                bridge.mapReady();
                emitViewport();
            } catch (error) {
                notifyError("amap-js", "地图初始化失败：" + error.message);
            }
        });
    }

    window.divineMap = {
        initialize: initializeMap,
        setPlaces: function (places) {
            if (!mapReady) {
                return;
            }
            Object.keys(markers).forEach(function (key) {
                markers[key].setMap(null);
            });
            markers = {};
            places.forEach(function (place) {
                var marker = new AMap.Marker({
                    position: [Number(place.longitude), Number(place.latitude)],
                    content: markerContent(place.color),
                    offset: new AMap.Pixel(-9, -9),
                    title: place.name
                });
                marker.on("click", function () {
                    openPlaceInfo(place, marker.getPosition());
                    bridge.markerClicked(Number(place.id));
                });
                marker.__place = place;
                marker.setMap(map);
                markers[String(place.id)] = marker;
            });
            rebuildCluster();
        },
        focusPlace: function (placeId) {
            var marker = markers[String(placeId)];
            if (!marker || !mapReady) {
                return;
            }
            map.setZoomAndCenter(Math.max(map.getZoom(), 15), marker.getPosition());
            if (marker.__place) {
                openPlaceInfo(marker.__place, marker.getPosition());
            }
        },
        showPendingPlace: function (longitude, latitude) {
            if (!mapReady) {
                return;
            }
            var content = document.createElement("div");
            content.className = "pending-marker";
            if (!pendingMarker) {
                pendingMarker = new AMap.Marker({
                    position: [Number(longitude), Number(latitude)],
                    content: content,
                    offset: new AMap.Pixel(-10, -10),
                    draggable: true
                });
                pendingMarker.on("dragend", function () {
                    var position = pendingMarker.getPosition();
                    bridge.pendingMarkerMoved(position.lng, position.lat);
                });
                pendingMarker.setMap(map);
            } else {
                pendingMarker.setContent(content);
                pendingMarker.setPosition([Number(longitude), Number(latitude)]);
                pendingMarker.show();
            }
            map.setCenter([Number(longitude), Number(latitude)]);
        },
        clearPendingPlace: function () {
            if (pendingMarker) {
                pendingMarker.setMap(null);
                pendingMarker = null;
            }
        },
        requestCenter: function () {
            if (!mapReady) {
                return;
            }
            var center = map.getCenter();
            bridge.mapCenterResult(center.lng, center.lat);
        },
        addTestMarker: function () {
            this.setPlaces([{
                id: -1,
                name: "测试标记",
                longitude: map ? map.getCenter().lng : 116.397428,
                latitude: map ? map.getCenter().lat : 39.90923,
                color: "#d94436"
            }]);
        }
    };

    installBridge(function () {
        status("地图桥已连接，等待应用初始化。");
    });
}());
