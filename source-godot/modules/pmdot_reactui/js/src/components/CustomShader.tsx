import type { ReactNode } from "react";

export type CustomShaderProps = {
    shader: string;
    uniforms?: Record<string, number | number[]>;
    callFunction?: () => void;
    children?: ReactNode;
};

export function CustomShader({
    shader,
    uniforms,
    callFunction,
    children
}: CustomShaderProps) {
    return (
        <ui-custom-shader
            shader={shader}
            uniforms={uniforms}
            callFunction={callFunction}
        >
            {children}
        </ui-custom-shader>
    );
}