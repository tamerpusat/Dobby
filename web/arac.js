// Odanın ortak araçları: her açılışta aynı görünen rastgelelik, malzeme ve çizerek yapılan dokular.
import * as THREE from 'three';

let tohum = 7; export const rast = () => ((tohum = (tohum * 16807) % 2147483647) / 2147483647);   // her açılışta aynı oda
export const std = (color, ek = {}) => new THREE.MeshStandardMaterial({color, roughness: 0.85, ...ek});
export function tuval(w, h, ciz) { const c = document.createElement('canvas'); c.width = w; c.height = h; ciz(c.getContext('2d'), w, h); const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; return t; }
