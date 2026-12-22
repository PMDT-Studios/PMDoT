import "./polyfills";
import * as React from "react";
import * as jsxRuntime from "react/jsx-runtime";
import Renderer from "./reconciler";
import { View } from "./components/View";
import { Text } from "./components/Text";
import { Image } from "./components/Image";
import { Scroll } from "./components/Scroll";
import { CustomShader } from "./components/CustomShader";

(globalThis as any).PMDot = {
    React,
    jsxRuntime,
    components: { View, Text, Image, Scroll, CustomShader },
    render: (Scene: any, props?: any) => Renderer.render(React.createElement(Scene, props)),
    onClick: Renderer.onClick,
};

const modules: Record<string, unknown> = {
    pmdot: { View, Text, Image, Scroll, CustomShader },
    react: React,
    "react/jsx-runtime": jsxRuntime,
};

(globalThis as any).require = (name: string) => modules[name];

(globalThis as any).callFunction = Renderer.callFunction;

export { View, Text, Image, Scroll, CustomShader, Renderer };

export type { ViewProps } from "./components/View";
export type { TextProps } from "./components/Text";
export type { ImageProps } from "./components/Image";
export type { ScrollProps } from "./components/Scroll";
export type { CustomShaderProps } from "./components/CustomShader";