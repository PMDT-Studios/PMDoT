import type { ReactNode } from "react";

export type TextProps = {
    color?: string;
    fontSize?: number;

    fontFamily?: string;
    fontWeight?: "normal" | "bold";

    textAlign?: "left" | "center" | "right";

    callFunction?: () => void;

    children?: ReactNode;
};

export function Text({
    color,
    fontSize,
    fontFamily,
    fontWeight,
    textAlign,
    callFunction,
    children
}: TextProps) {
    return (
        <ui-text
            color={color}
            fontSize={fontSize}
            fontFamily={fontFamily}
            fontWeight={fontWeight}
            textAlign={textAlign}
            callFunction={callFunction}
        >
            {children}
        </ui-text>
    );
}
