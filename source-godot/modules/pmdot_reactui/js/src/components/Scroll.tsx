import type { ReactNode } from "react";

export type ScrollProps = {
    width?: number;
    height?: number;

    direction?: "vertical" | "horizontal";

    scrollX?: number;
    scrollY?: number;

    scrollbarVisible?: boolean;

    callFunction?: () => void;

    children?: ReactNode;
};

export function Scroll({
    width,
    height,
    direction,
    scrollX,
    scrollY,
    scrollbarVisible,
    callFunction,
    children
}: ScrollProps) {
    return (
        <ui-scroll
            width={width}
            height={height}
            direction={direction}
            scrollX={scrollX}
            scrollY={scrollY}
            scrollbarVisible={scrollbarVisible}
            callFunction={callFunction}
        >
            {children}
        </ui-scroll>
    );
}